"""Build editor target, then run the native game in the installed Unreal editor."""
import argparse, pathlib, platform, subprocess, os, sys, tempfile
p=argparse.ArgumentParser()
p.add_argument('--ue',default=os.getenv('UE_ROOT'),help='Unreal installation directory containing Engine')
p.add_argument('--smoke',action='store_true')
a=p.parse_args()
if not a.ue: sys.exit('Supply --ue or set UE_ROOT to your installed UE 5.6 folder')
engine=pathlib.Path(a.ue).resolve()/'Engine'
root=pathlib.Path(__file__).resolve().parent
target,build,editor={
 'Windows':('Win64','Build.bat','UnrealEditor.exe'),
 'Darwin':('Mac','Mac/Build.sh','UnrealEditor.app/Contents/MacOS/UnrealEditor'),
 'Linux':('Linux','Linux/Build.sh','UnrealEditor')
}[platform.system()]
builder=engine/'Build/BatchFiles'/build
exe=engine/'Binaries'/target/editor
for item in (builder,exe):
 if not item.is_file():sys.exit(f'Missing {item}')
project=str(root/'SporeRun.uproject')
subprocess.run([str(builder),'SporeRunEditor',target,'Development','-Project='+project,'-WaitMutex'],check=True,cwd=root)
cmd=[str(exe),project,'/Engine/Maps/Entry','-game','-log']
if a.smoke:
 with tempfile.TemporaryDirectory() as tmp:
  log=pathlib.Path(tmp)/'test.log'
  subprocess.run(cmd+['-NullRHI','-unattended','-nosound','-NoSplash','-ExecCmds=QUIT','-abslog='+str(log)],check=True,timeout=900)
  if 'SPORE_BASIN_READY' not in log.read_text(errors='replace'):sys.exit('Basin startup was not confirmed')
else: subprocess.run(cmd,check=True)
