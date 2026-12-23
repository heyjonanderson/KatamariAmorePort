# The import page in WebKitGTK (the engine Safari uses): apt install webkit2gtk-driver xvfb, pip install selenium, serve a release folder on :8124, put the IPA at the path below. xvfb-run -a python3 tests/import_webkit.py
import time,sys
from selenium import webdriver
from selenium.webdriver.common.by import By
o=webdriver.WebKitGTKOptions(); o.binary_location='/usr/lib/x86_64-linux-gnu/webkit2gtk-4.1/MiniBrowser'; o.add_argument('--automation')
from selenium.webdriver.webkitgtk.service import Service
d=webdriver.WebKitGTK(options=o,service=Service('/usr/bin/WebKitWebDriver')); d.set_window_size(1000,650); d.set_script_timeout(60)
U='http://localhost:8124/'; J=d.execute_script
try:
    d.get(U+'menu.html'); time.sleep(3); print('UA',J('return navigator.userAgent')); print('url',d.current_url)
    print('caps',J("return {ds:typeof DecompressionStream, raw:(()=>{try{new DecompressionStream('deflate-raw');return true}catch(e){return String(e)}})(), idb:typeof indexedDB, est:typeof (navigator.storage&&navigator.storage.estimate), worker:typeof Worker, oc:typeof OffscreenCanvas, gl:!!document.createElement('canvas').getContext('webgl')}"))
    print('estimate',d.execute_async_script("const cb=arguments[0];if(!navigator.storage||!navigator.storage.estimate)cb('none');else navigator.storage.estimate().then(e=>cb([e.quota/1e6,e.usage/1e6]),e=>cb(String(e)))"))
    t=time.time(); d.find_element(By.ID,'file').send_keys('/tmp/w/wk/clutch.ipa')
    while time.time()-t<240:
        r=J("return [!document.getElementById('sDone').hidden, document.getElementById('err').hidden?'':document.getElementById('err').textContent, document.getElementById('step').textContent, document.getElementById('fill').style.width]")
        if r[0] or r[1]: break
        time.sleep(1)
    print('import',round(time.time()-t,1),'s',r,J("return document.getElementById('sum').textContent")); d.save_screenshot('/tmp/w/wk/import.png')
    for q in ['menu.html?screen=stage','game.html?stage=S001&mode=timeattack','game.html?stage=S012&mode=timeattack','game.html?stage=S021&mode=extra']:
        d.get(U+q); J("window.__e=[];addEventListener('error',e=>__e.push(e.message));addEventListener('unhandledrejection',e=>__e.push(String(e.reason)))"); time.sleep(14)
        print(q,J("return {mounted:!!KData.mounted, imported:!!KData.imported, ready:window.__kg?__kg.ready:null, frames:window.__kg?__kg.frames:null, err:(window.__kg?__kg.err:[]).concat(__e), tiles:document.querySelectorAll('#stTiles > *').length}")); d.save_screenshot('/tmp/w/wk/'+q.split('=')[1][:4]+'.png')
    print('audio',d.execute_async_script("const cb=arguments[0];(async()=>{const s=document.createElement('script');s.src='imp/audio_caf.js';document.head.appendChild(s);await new Promise(r=>s.onload=r);const b=await KData.buf('audio/KD_BGM_00.caf');const c=KImp_caf.decodeCaf(new Uint8Array(b));return [c.sampleRate,c.channels,c.frames]})().then(cb,e=>cb(String(e)))"))
finally:
    d.quit()
