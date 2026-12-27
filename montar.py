"""Compila o adaptador para o R36S e gera o lancador de arquivo unico.

Uso:  pip install ziglang
      python montar.py            gera "Demons Souls TESTE v2.sh"
      python montar.py --testar   tambem roda o teste no PC (Windows)
"""
import base64
import hashlib
import pathlib
import subprocess
import sys
import tempfile

AQUI = pathlib.Path(__file__).resolve().parent
FONTE = AQUI / "fonte"
SAIDA = AQUI / "Demons Souls TESTE v2.sh"
ZIG = [sys.executable, "-m", "ziglang", "cc"]


def main():
    with tempfile.TemporaryDirectory() as t:
        if "--testar" in sys.argv:
            exe = pathlib.Path(t) / "teste.exe"
            subprocess.run(ZIG + ["-target", "x86-windows-gnu", "-O1", "-o", str(exe),
                                  str(FONTE / "teste.c")], check=True)
            subprocess.run([str(exe)], check=True)
        lib = pathlib.Path(t) / "libadaptador-vk.so"
        subprocess.run(ZIG + ["-target", "arm-linux-gnueabihf.2.28", "-O2", "-Wall", "-Wextra",
                              "-shared", "-fPIC", "-fvisibility=hidden", "-s",
                              "-Wl,-soname,libadaptador-vk.so", "-o", str(lib),
                              str(FONTE / "adaptador.c"), "-ldl"], check=True)
        dados = lib.read_bytes()
    soma = hashlib.sha256(dados).hexdigest()
    modelo = (FONTE / "lancador.modelo.sh").read_bytes().replace(b"\r\n", b"\n")
    SAIDA.write_bytes(modelo.replace(b"@SHA256@", soma.encode()) + base64.encodebytes(dados))
    print("gerado:", SAIDA.name, "| biblioteca sha256:", soma)


if __name__ == "__main__":
    main()
