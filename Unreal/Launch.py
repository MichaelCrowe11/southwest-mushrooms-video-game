"""Build editor target, then run the native game in the installed Unreal editor."""
import argparse, pathlib, platform, subprocess, os, sys, tempfile
p=argparse.ArgumentParser()
p.add_argument('--ue',default=os.getenv('UE_ROOT'),help='Unreal installation directory containing Engine')
p.add_argument('--smoke',action='store_true')
mode=p.add_mutually_exclusive_group()
mode.add_argument('--archive',type=pathlib.Path,help='Run startup check then build a desktop package into a new folder')
mode.add_argument('--stream',action='store_true',help='Run against the local Pixel Streaming signalling server')
mode.add_argument('--ios',type=pathlib.Path,help='Build and stage a development iPhone package on a Mac')
p.add_argument('--device',help='Install and launch on this paired iPhone after --ios packaging')
a=p.parse_args()
if a.device is not None and not a.ios:
 p.error('--device requires --ios')
if a.ios and platform.system()!='Darwin':
 sys.exit('Native iOS packaging needs macOS, Xcode and Unreal 5.9 with iOS support')
if a.ios and a.ios.exists() and (not a.ios.is_dir() or any(a.ios.iterdir())):
 sys.exit('Choose an empty iOS archive directory')
if a.stream and (a.smoke or platform.system() not in ('Windows','Linux')):
 p.error('Streaming requires a graphical Windows or Linux launch')
if not a.ue and platform.system()=='Darwin':
 a.ue='/Users/Shared/Epic Games/UE_5.9'
if not a.ue: sys.exit('Supply --ue or set UE_ROOT to your installed UE 5.9 folder')
engine=pathlib.Path(a.ue).resolve()/'Engine'
root=pathlib.Path(__file__).resolve().parent
target,build,editor={
 'Windows':('Win64','Build.bat','UnrealEditor.exe'),
 'Darwin':('Mac','Mac/Build.sh','UnrealEditor.app/Contents/MacOS/UnrealEditor'),
 'Linux':('Linux','Linux/Build.sh','UnrealEditor')
}[platform.system()]
builder=engine/'Build/BatchFiles'/build
exe=engine/'Binaries'/target/editor
if not builder.is_file():sys.exit(f'Missing {builder}')
source_mac=target=='Mac' and not (engine/'Build/InstalledBuild.txt').exists()
if not source_mac and not exe.is_file():sys.exit(f'Missing {exe}')
if a.device is not None:
 from Tools.ios_device import preflight,install
 preflight(a.device)
project=str(root/'SporeRun.uproject')
editor_args=[str(builder),'SporeRunEditor',target,'Development','-Project='+project,'-WaitMutex']
if source_mac:
 subprocess.run(['bash',str(engine/'Build/BatchFiles/BuildUBT.sh')],check=True,cwd=root)
 editor_args.append('-buildscw')
subprocess.run(editor_args,check=True,cwd=root)
if not exe.is_file():sys.exit(f'Missing editor after build: {exe}')
subprocess.run([str(exe),project,'-run=BasinBake','-NullRHI','-nosound','-NoSplash','-unattended','-NoP4'],check=True,timeout=900)
cmd=[str(exe),project,'/Engine/Maps/Entry','-game','-log']
if a.smoke or a.archive or a.ios:
 with tempfile.TemporaryDirectory() as tmp:
  log=pathlib.Path(tmp)/'test.log'
  subprocess.run(cmd+['-NullRHI','-unattended','-nosound','-NoSplash','-SporeSmoke','-abslog='+str(log)],check=True,timeout=900)
  if 'SPORE_BASIN_READY' not in log.read_text(errors='replace'):sys.exit('Basin startup was not confirmed')
 if a.ios:
  from Tools.ios_package import command,verify
  dest=a.ios.resolve()
  subprocess.run(['xcrun','--sdk','iphoneos','--show-sdk-version'],check=True)
  subprocess.run(command(engine,project,dest),cwd=root,check=True)
  package=verify(dest)
  print('Verified package layout:',package)
  if a.device is not None:
   install(package,a.device)
   print('Xcode accepted the launch request. Check the opening scene on the iPhone.')
 elif a.archive:
  out=a.archive.resolve()
  if out.exists() and (not out.is_dir() or any(out.iterdir())):
   sys.exit('Choose an empty archive directory')
  uat=engine/'Build/BatchFiles'/('RunUAT.bat' if target=='Win64' else 'RunUAT.sh')
  subprocess.run([str(uat),'BuildCookRun','-project='+project,'-platform='+target,
   '-clientconfig=Development','-map=/Engine/Maps/Entry','-noP4','-unattended',
   '-build','-cook','-stage','-pak','-archive','-archivedirectory='+str(out)],check=True,cwd=root)
  binary={'Win64':'SporeRun.exe','Mac':'SporeRun.app','Linux':'SporeRun'}[target]
  if not any(out.rglob(binary)) or not any(out.rglob('*.pak')):
   sys.exit('Missing packaged game or cooked content')
  print('Desktop archive:',out)
else:
 if a.stream:
  cmd+=['-RenderOffscreen','-ForceRes','-ResX=1920','-ResY=1080','-AudioMixer','-PixelStreamingURL=ws://127.0.0.1:8888']
 subprocess.run(cmd,check=True)
