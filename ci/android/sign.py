#!/usr/bin/env python3
"""Sign only inside protected environment; verify permanent identity; encrypt internal delivery."""
import base64,hashlib,hmac,os,re,ssl,subprocess,sys,tempfile
from pathlib import Path
expected='ecd95d68197c0eb9c115ca8316971f2543225e0dd5de5adc15cf53f46669939a'
apk,output,cert=map(Path,sys.argv[1:]); env=dict(os.environ)
password=env.pop('HELYS_SIGNING_PASSWORD',''); encoded=env.pop('HELYS_SIGNING_P12_B64','')
if not password or not encoded:raise SystemExit('Protected Helys signing secrets are missing')
if hashlib.sha256(ssl.PEM_cert_to_DER_cert(cert.read_text())).hexdigest()!=expected:raise SystemExit('Public certificate mismatch')
env['HELYS_PASS']=password
signer=Path(os.environ['ANDROID_HOME'])/'build-tools/35.0.0/apksigner'
with tempfile.TemporaryDirectory() as d:
    key=Path(d)/'release.p12';key.write_bytes(base64.b64decode(encoded.strip(),validate=True));key.chmod(0o600)
    der=subprocess.check_output(['keytool','-exportcert','-keystore',str(key),'-storetype','PKCS12','-alias','devx-helys-engine','-storepass:env','HELYS_PASS'],env=env)
    if hashlib.sha256(der).hexdigest()!=expected:raise SystemExit('Incorrect permanent key')
    subprocess.run([str(signer),'sign','--ks',str(key),'--ks-type','PKCS12','--ks-key-alias','devx-helys-engine','--ks-pass','env:HELYS_PASS','--key-pass','env:HELYS_PASS','--out',str(output),str(apk)],env=env,check=True)
report=subprocess.check_output([str(signer),'verify','--verbose','--print-certs',str(output)],text=True)
if [x.lower() for x in re.findall(r'^Signer #\d+ certificate SHA-256 digest: ([0-9a-fA-F]+)$',report,re.M)]!=[expected]:raise SystemExit('Unexpected APK certificate')
print(report)
# The immutable signing secret remains private; use a domain-separated key so the
# public Actions artifact is an authenticated encrypted internal-test APK only.
passphrase=hmac.new(password.encode(),b'helys-internal-apk-envelope-v1',hashlib.sha256).hexdigest().encode()+b'\n'
subprocess.run(['gpg','--batch','--yes','--pinentry-mode','loopback','--passphrase-fd','0','--symmetric','--cipher-algo','AES256','--output',str(output)+'.gpg',str(output)],input=passphrase,check=True,env={k:v for k,v in env.items() if k!='HELYS_PASS'})
print('Verified permanent signer and encrypted internal APK envelope')
