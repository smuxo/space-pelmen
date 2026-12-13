from pathlib import Path
import argparse
import base64
import configparser
import json
import os
import secrets
import shutil
import subprocess
import sys
import zipfile

root=Path(__file__).resolve().parents[1]
project=root/"SpacePelmen.uproject"
parser=argparse.ArgumentParser()
parser.add_argument("--ue",default=os.getenv("UE_ROOT",""))
parser.add_argument("--release",action="store_true")
parser.add_argument("--art-only",action="store_true")
args=parser.parse_args()
engine=Path(args.ue)/"Engine"
ver=engine/"Build/Build.version"
if not ver.is_file():
    sys.exit("Укажите корневую папку UE 5.9 через --ue")
data=json.loads(ver.read_text(encoding="utf-8-sig"))
if (data["MajorVersion"],data["MinorVersion"])!=(5,9):
    sys.exit("Нужен Unreal Engine 5.9.x")
win=os.name=="nt"
host="Win64" if win else "Linux"
batch=engine/"Build/BatchFiles"
build=batch/"Build.bat" if win else batch/"Linux/Build.sh"
uat=batch/("RunUAT.bat" if win else "RunUAT.sh")
editor=engine/"Binaries"/host/("UnrealEditor-Cmd.exe" if win else "UnrealEditor")
def run(argv):
    subprocess.run([str(x) for x in argv],cwd=root,check=True)
for path in [build,editor,uat]:
    if not path.is_file():
        sys.exit("Не найден "+str(path))
marker=root/"Saved/ArtReady.txt"
marker.parent.mkdir(exist_ok=True)
marker.unlink(missing_ok=True)
run([build,"SpacePelmenEditor",host,"Development","-Project="+str(project),"-WaitMutex","-NoHotReloadFromIDE"])
if not marker.is_file():
    run([editor,project,"-run=pythonscript","-script="+str(root/"Tools/BuildArt.py"),"-unattended","-nop4","-nosplash","-nullrhi","-stdout","-FullStdOutLogOutput"])
if not marker.exists() or not all((root/"Content/Flight"/(x+".uasset")).is_file() for x in ["Hull","Alloy","Silicon","Lamp","Sky","Planet","terrain","land","clouds","earth_nasa","StarAtlas"]):
    sys.exit("Не удалось создать материалы")
if args.art_only:
    sys.exit(0)
if args.release:
    conf=configparser.ConfigParser(strict=False,interpolation=None)
    conf.read(root/"Config/DefaultEngine.ini",encoding="utf-8-sig")
    android=conf["/Script/AndroidRuntimeSettings.AndroidRuntimeSettings"]
    if not all(android.get(k,"").strip() for k in ["KeyStore","KeyAlias","KeyStorePassword"]):
        sys.exit("Укажите Distribution Signing в Unreal Editor перед сборкой релиза")
    if not (root/"Build/Android"/android["KeyStore"]).is_file():
        sys.exit("Не найден ключ подписи в Build/Android")
    crypto=root/"Config/DefaultCrypto.ini"
    if not crypto.exists():
        key=base64.b64encode(secrets.token_bytes(32)).decode("ascii")
        with crypto.open("x",encoding="utf-8") as file:
            file.write("[/Script/CryptoKeys.CryptoKeysSettings]\nEncryptionKey="+key+"\nbEncryptPakIniFiles=True\nbEncryptPakIndex=True\nbEncryptUAssetFiles=True\nbEncryptAllAssetFiles=True\n")
    else:
        cfg=configparser.ConfigParser(strict=False,interpolation=None)
        cfg.read(crypto,encoding="utf-8-sig")
        section=cfg["/Script/CryptoKeys.CryptoKeysSettings"]
        if not section.get("EncryptionKey") or not section.getboolean("bEncryptPakIndex") or not section.getboolean("bEncryptAllAssetFiles"):
            sys.exit("Проверьте Encryption Key, Encrypt Pak Index и Encrypt All Asset Files")
profile="Shipping" if args.release else "Development"
output=root/"Saved"/"Packages"/profile/secrets.token_hex(4)
output.mkdir(parents=True)
command=[uat,"BuildCookRun","-project="+str(project),"-noP4","-platform=Android","-clientconfig="+profile,"-cookflavor=ASTC","-build","-cook","-stage","-pak","-iostore","-compressed","-package","-archive","-archivedirectory="+str(output),"-unattended","-utf8output","-map=/Engine/Maps/Entry"]
if args.release:
    command+=["-distribution","-nodebuginfo"]
run(command)
apks=list(output.rglob("*.apk"))
if len(apks)!=1:
    sys.exit("Проверьте APK в "+str(output))
apk=apks[0]
with zipfile.ZipFile(apk) as z:
    assert z.testzip() is None
    assert "AndroidManifest.xml" in z.namelist()
    assert any(x.startswith("lib/arm64-v8a/") and x.endswith(".so") for x in z.namelist())
    assert any(x.startswith("assets/") and z.getinfo(x).file_size>100000 for x in z.namelist())
sdk=Path(os.getenv("ANDROID_HOME",os.getenv("ANDROID_SDK_ROOT","")))
def tool(name):
    target=shutil.which(name)
    if target:
        return target
    hits=sorted((sdk/"build-tools").glob("*/"+name+(".bat" if win and name=="apksigner" else ".exe" if win else "")))
    if not hits:
        sys.exit("Не найден "+name+". Задайте ANDROID_HOME")
    return str(hits[-1])
run([tool("apksigner"),"verify","--verbose",apk])
badging=subprocess.check_output([tool("aapt"),"dump","badging",str(apk)],text=True,encoding="utf-8",errors="replace")
if "versionName='0.0.1'" not in badging or "name='dev.smuxo.spacepelmen.ue'" not in badging:
    sys.exit("Не совпадает версия или имя пакета")
if args.release:
    matches=list((root/"Intermediate/Android").rglob("mapping.txt"))
    if not any(x.stat().st_size>0 and "release" in str(x).lower() for x in matches):
        sys.exit("APK собран, но нет подтверждения выполнения R8. Проверьте mapping.txt")
print(apk)
