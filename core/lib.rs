//! Small dependency-free core shared with the Windows GUI via the C ABI.
#![cfg_attr(not(test), no_std)]

#[no_mangle]
pub extern "C" fn vy_edge(target: u32, w: u32, h: u32) -> u32 {
    let target = target.min(4320);
    let short = w.min(h);
    let long = w.max(h);
    if short < 100 || long > 99999 {
        return target * 16 / 9;
    }
    long.min((target * long + short / 2) / short)
}

// Return the requested video bitrate in Mbps. Zero selects the manual settings.
#[no_mangle]
pub extern "C" fn vy_bitrate(preset: i32) -> u32 {
    match preset {
        1 => 4,
        2 => 12,
        3 => 24,
        4 => 16,
        5 => 40,
        _ => 0,
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    #[test]
    fn tall_landscape_and_small() {
        assert_eq!(vy_edge(1080, 1080, 2400), 2400);
        assert_eq!(vy_edge(1080, 3200, 1440), 2400);
        assert_eq!(vy_edge(1080, 720, 1600), 1600);
        assert_eq!(vy_edge(720, 0, 0), 1280);
        assert_eq!(vy_edge(u32::MAX, 1, u32::MAX), 7680);
    }
    #[test]
    fn manual_fallback() {
        assert_eq!(vy_bitrate(-1), 0);
        assert_eq!(vy_bitrate(2), 12);
    }
}

// Keep the capture profile independent of the metrics overlay.
#[no_mangle]
pub extern "C" fn vy_height(preset: i32, manual: i32) -> i32 {
    match preset { 1 => 720, 2..=5 => 1080, _ => manual }
}

#[no_mangle]
pub extern "C" fn vy_fps(preset: i32, manual: i32) -> i32 {
    match preset { 1 => 30, 2 | 3 => 60, 4 | 5 => 120, _ => manual }
}

// Android dumpsys reports temperatures in tenths of a degree Celsius.
// -1 denotes missing battery data. Never substitute a target for a measurement.
#[no_mangle]
pub extern "C" fn vy_charge(level: i32, scale: i32) -> i32 {
    if scale <= 0 || scale > 100000 || level < 0 || level > scale { return -1; }
    (level * 100 + scale / 2) / scale
}

#[no_mangle]
pub extern "C" fn vy_temp_valid(temp: i32) -> i32 {
    (-500..=1200).contains(&temp) as i32
}

// Parse the last "N fps" sample from one scrcpy log line without allocating.
fn parse_fps(line: &[u8]) -> i32 {
    let mut value: i32 = -1;
    let mut last = -1;
    let mut suffix = 0;
    for &byte in line {
        if byte.is_ascii_digit() {
            value = if value > 999 { 10000 } else { value.max(0) * 10 + (byte-b'0') as i32 };
            suffix = 0;
        } else {
            match (suffix, byte) {
                (0, b' ') if value >= 0 => suffix = 1,
                (1, b'f' | b'F') => suffix = 2,
                (2, b'p' | b'P') => suffix = 3,
                (3, b's' | b'S') if value <= 1000 => {
                    last = value;
                    value = -1;
                    suffix = 0;
                }
                _ => { value = -1; suffix = 0; }
            }
        }
    }
    last
}

/// # Safety
/// The caller supplies a readable buffer of len bytes for the duration of the call.
#[no_mangle]
pub unsafe extern "C" fn vy_observed_fps(data: *const u8, len: usize) -> i32 {
    if data.is_null() || len > 16384 { return -1; }
    parse_fps(unsafe { core::slice::from_raw_parts(data,len) })
}

#[cfg(test)]
mod metrics {
    use super::*;
    #[test]
    fn profiles() {
        assert_eq!(vy_fps(4,30),120);
        assert_eq!(vy_height(1,1080),720);
        assert_eq!(vy_fps(0,90),90);
        assert_eq!(vy_height(0,720),720);
    }
    #[test]
    fn samples() {
        assert_eq!(parse_fps(b"INFO: 59 fps (+2 frames skipped)"),59);
        assert_eq!(parse_fps(b"INFO: 0 fps"),0);
        assert_eq!(parse_fps(b"60 FPS\n23 fps"),23);
        assert_eq!(parse_fps(b"Texture: 1080x2400"),-1);
        assert_eq!(parse_fps(b"99999999999999999999999 fps"),-1);
        assert_eq!(vy_charge(72,80),90);
        assert_eq!(vy_charge(0,100),0);
        assert_eq!(vy_charge(-1,100),-1);
        assert_eq!(vy_charge(101,100),-1);
        assert_eq!(vy_charge(100,0),-1);
        assert_eq!(vy_temp_valid(330),1);
        assert_eq!(vy_temp_valid(-999),0);
    }
}

// Only retry a failed launch. A client, recording or explicit stop owns its session.
#[no_mangle]
pub extern "C" fn vy_airplay_retry(elapsed_ms: i64, compatibility: i32, client: i32,
                                    recording: i32, stopping: i32) -> i32 {
    ((0..15000).contains(&elapsed_ms) && compatibility == 0 && client == 0
        && recording == 0 && stopping == 0) as i32
}

#[test]
fn airplay_startup() {
    assert_eq!(vy_airplay_retry(14999,0,0,0,0),1);
    assert_eq!(vy_airplay_retry(15000,0,0,0,0),0);
    assert_eq!(vy_airplay_retry(10,1,0,0,0),0);
    assert_eq!(vy_airplay_retry(10,0,1,0,0),0);
    assert_eq!(vy_airplay_retry(10,0,0,1,0),0);
    assert_eq!(vy_airplay_retry(10,0,0,0,1),0);
}
