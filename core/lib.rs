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
