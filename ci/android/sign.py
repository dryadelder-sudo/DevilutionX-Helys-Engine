#!/usr/bin/env python3
"""Align/sign only inside the protected environment and verify the permanent key."""
import base64
import hashlib
import os
import re
import ssl
import subprocess
import sys
import tempfile
from pathlib import Path

from apk_package import compare, payload

EXPECTED = "ecd95d68197c0eb9c115ca8316971f2543225e0dd5de5adc15cf53f46669939a"


def main():
    apk, output, cert = map(Path, sys.argv[1:])
    if apk.resolve() == output.resolve() or output.suffix != ".apk":
        raise SystemExit("Require a separate final .apk path")
    env = dict(os.environ)
    password = env.pop("HELYS_SIGNING_PASSWORD", "")
    encoded = env.pop("HELYS_SIGNING_P12_B64", "")
    if not password or not encoded:
        raise SystemExit("Protected Helys signing secrets are missing")
    if hashlib.sha256(ssl.PEM_cert_to_DER_cert(cert.read_text())).hexdigest() != EXPECTED:
        raise SystemExit("Public certificate mismatch")
    payload(apk, require_unsigned=True)
    env["HELYS_PASS"] = password
    tools = Path(os.environ["ANDROID_HOME"]) / "build-tools/35.0.0"
    signer = str(tools / "apksigner")
    aligner = str(tools / "zipalign")
    with tempfile.TemporaryDirectory() as d:
        key = Path(d) / "release.p12"
        key.write_bytes(base64.b64decode(encoded.strip(), validate=True))
        key.chmod(0o600)
        der = subprocess.check_output(
            ["keytool", "-exportcert", "-keystore", str(key), "-storetype", "PKCS12",
             "-alias", "devx-helys-engine", "-storepass:env", "HELYS_PASS"],
            env=env,
        )
        if hashlib.sha256(der).hexdigest() != EXPECTED:
            raise SystemExit("Incorrect permanent key")
        # Android requires uncompressed resources to be aligned; align BEFORE signing.
        aligned = Path(d) / "aligned-unsigned.apk"
        subprocess.run([aligner, "-f", "-P", "16", "4", str(apk), str(aligned)], check=True)
        compare(apk, aligned, require_unsigned=True)
        subprocess.run(
            [signer, "sign", "--ks", str(key), "--ks-type", "PKCS12",
             "--ks-key-alias", "devx-helys-engine", "--ks-pass", "env:HELYS_PASS",
             "--key-pass", "env:HELYS_PASS", "--v1-signing-enabled", "true",
             "--v2-signing-enabled", "true", "--v3-signing-enabled", "true",
             "--out", str(output), str(aligned)],
            env=env, check=True,
        )
    report = subprocess.check_output([signer, "verify", "--verbose", "--print-certs", str(output)], text=True)
    if [x.lower() for x in re.findall(r"^Signer #\d+ certificate SHA-256 digest: ([0-9a-fA-F]+)$", report, re.M)] != [EXPECTED]:
        raise SystemExit("Unexpected APK certificate")
    if not re.search(r"^Verified using v2 scheme .*: true$", report, re.M):
        raise SystemExit("APK v2 signature is not verified")
    subprocess.run([aligner, "-c", "-P", "16", "4", str(output)], check=True)
    compare(apk, output)
    print(report)
    print("Verified permanent signer, unchanged payload and final APK alignment")


if __name__ == "__main__":
    main()
