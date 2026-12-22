import os,subprocess as sp, pathlib, tempfile, secrets,re
d=pathlib.Path('dist').resolve()
b=d/'airplay/bin'
with tempfile.TemporaryDirectory() as home:
 env=dict(os.environ,PATH=str(b)+';'+os.environ['PATH'],HOME=home,GST_PLUGIN_SYSTEM_PATH_1_0=str(d/'airplay/lib/gstreamer-1.0'),GST_REGISTRY_FORK='no',GST_REGISTRY=home+'/gst.bin')
 for mode in ['hidden','cwd','path','all','no-console']:
    args=['-vs','d3d11videosink','-as','wasapisink']
    print(mode)
    si=sp.STARTUPINFO()
    if mode in ('hidden','all'):
        si.dwFlags|=sp.STARTF_USESHOWWINDOW
        si.wShowWindow=0
    env['PATH']=str(b)+';'+(os.environ["SystemRoot"]+'\\System32;'+os.environ["SystemRoot"] if mode in ('path','all','no-console') else os.environ['PATH'])
    pin=str(1000+secrets.randbelow(9000))
    print(args)
    p=sp.Popen([b/'uxplay.exe','-n','VyCast','-nh','-s','1920x1080','-fps','60','-pin',pin]+args,stdin=sp.DEVNULL,stdout=sp.PIPE,stderr=sp.STDOUT,cwd=b if mode in ("cwd","all","no-console") else d,env=env,startupinfo=si,creationflags=sp.CREATE_NO_WINDOW if mode=="no-console" else sp.CREATE_NEW_CONSOLE)
    try:
        out=p.communicate(timeout=4)[0]
        print('exit',p.returncode)
    except sp.TimeoutExpired:
        print('still running')
        p.terminate()
        out=p.communicate()[0]
    for line in out.decode(errors='replace').splitlines():
        if not re.search('pin|device|address|key|connection request|client|[0-9]+[.][0-9]+[.][0-9]+[.][0-9]+',line,re.I): print(line.replace(pin,'***')[:220])
