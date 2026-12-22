#!/usr/bin/env python3
"""Prova da devolução das notificações (tarefa 03, decisão 0003).

Reproduz, em um barramento D-Bus privado criado por este script, a disputa
pelo nome org.freedesktop.Notifications com as mesmas opções que o plasmashell
usa (plasma-workspace 6.8.3, libnotificationmanager/server_p.cpp:103-105).

Uso: python3 devolucao-das-notificacoes.py
Sai com 0 se todo cenário deu o resultado esperado; cada cenário imprime o que
observou. Nunca toca o barramento da sessão: o endereço do barramento privado
é passado explicitamente e o script aborta se ele coincidir com o da sessão.
"""

import os
import signal
import subprocess
import sys
import tempfile
import time

import dbus
import dbus.bus

NOME = "org.freedesktop.Notifications"

# Opções de RequestName (especificação do D-Bus)
PERMITE_TROCA = 1  # DBUS_NAME_FLAG_ALLOW_REPLACEMENT
TOMA = 2  # DBUS_NAME_FLAG_REPLACE_EXISTING
SEM_FILA = 4  # DBUS_NAME_FLAG_DO_NOT_QUEUE

# O que o plasmashell pede: ReplaceExistingService + DontAllowReplacement, que o
# Qt traduz em DO_NOT_QUEUE | REPLACE_EXISTING (qdbusconnectioninterface.cpp:262-264).
PLASMASHELL = TOMA | SEM_FILA

RESPOSTA = {1: "dono", 2: "na fila", 3: "recusado (já tem dono)", 4: "já era o dono"}
DONO, NA_FILA, RECUSADO = 1, 2, 3

# Sem diretórios de serviço: nada do sistema é ativado dentro do barramento privado.
CONFIG = """<!DOCTYPE busconfig PUBLIC "-//freedesktop//DTD D-Bus Bus Configuration 1.0//EN"
 "http://www.freedesktop.org/standards/dbus/1.0/busconfig.dtd">
<busconfig>
  <type>session</type>
  <listen>unix:tmpdir=/tmp</listen>
  <policy context="default">
    <allow send_destination="*" eavesdrop="true"/>
    <allow eavesdrop="true"/>
    <allow own="*"/>
  </policy>
</busconfig>
"""


def conecta(endereco):
    if endereco == os.environ.get("DBUS_SESSION_BUS_ADDRESS"):
        sys.exit("ABORTADO: o endereço é o do barramento da sessão do usuário.")
    con = dbus.bus.BusConnection(endereco)
    if con.name_has_owner("org.kde.plasmashell"):
        sys.exit("ABORTADO: há um plasmashell neste barramento; não é o barramento privado.")
    return con


def papel(endereco, opcoes):
    """Processo que pede o nome uma única vez e fica parado.

    Como o plasmashell: não reage a NameLost, não pede de novo, não observa o
    nome ficar livre. "sair" na entrada padrão = saída limpa.
    """
    con = conecta(endereco)
    print(con.get_unique_name(), con.request_name(NOME, opcoes), flush=True)
    sys.stdin.readline()
    con.close()


class Processo:
    def __init__(self, endereco, opcoes):
        self.p = subprocess.Popen(
            [sys.executable, __file__, "--papel", endereco, str(opcoes)],
            stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
        unico, resposta = self.p.stdout.readline().split()
        self.unico, self.resposta = unico, int(resposta)

    def encerra(self, modo):
        if modo == "saída limpa":
            self.p.stdin.write("sair\n")
            self.p.stdin.close()
        elif modo == "falha (SIGKILL)":
            self.p.kill()
        elif modo == "fim de sessão (SIGTERM)":
            self.p.send_signal(signal.SIGTERM)
        self.p.wait(timeout=5)


class Barramento:
    def __enter__(self):
        self.config = tempfile.NamedTemporaryFile("w", suffix=".conf")
        self.config.write(CONFIG)
        self.config.flush()
        self.daemon = subprocess.Popen(
            ["dbus-daemon", "--config-file", self.config.name, "--nofork", "--print-address"],
            stdout=subprocess.PIPE, text=True)
        self.endereco = self.daemon.stdout.readline().strip()
        self.con = conecta(self.endereco)
        self.processos = []
        return self

    def __exit__(self, *_):
        for p in self.processos:
            if p.p.poll() is None:
                p.p.kill()
                p.p.wait()
        self.con.close()
        self.daemon.terminate()
        self.daemon.wait()
        self.config.close()

    def pede(self, opcoes):
        p = Processo(self.endereco, opcoes)
        self.processos.append(p)
        return p

    def encerra(self, processo, modo):
        processo.encerra(modo)
        while self.con.name_has_owner(processo.unico):  # espera o barramento notar
            time.sleep(0.01)

    def dono(self):
        # Só GetNameOwner: uma chamada de método ao nome poderia ativar um serviço.
        try:
            return self.con.get_name_owner(NOME)
        except dbus.DBusException:
            return None

    def fila(self):
        try:
            return [str(x) for x in self.con.call_blocking(
                "org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus",
                "ListQueuedOwners", "s", (NOME,))]
        except dbus.DBusException:
            return []


falhas = 0


def confere(descricao, obtido, esperado):
    global falhas
    ok = obtido == esperado
    falhas += not ok
    print(f"  [{'ok' if ok else 'FALHOU'}] {descricao}: {obtido}" + ("" if ok else f" (esperado: {esperado})"))


SAIDAS = ["saída limpa", "falha (SIGKILL)", "fim de sessão (SIGTERM)"]


def cenario_1():
    print("\n1. O plasmashell é o dono; a ilha tenta tomar o nome")
    for nome, opcoes, esperado in [
        ("tomar, sem fila", TOMA | SEM_FILA, RECUSADO),
        ("tomar, sem fila, permitindo troca", TOMA | SEM_FILA | PERMITE_TROCA, RECUSADO),
        ("tomar, aceitando fila", TOMA, NA_FILA),
    ]:
        with Barramento() as b:
            plasma = b.pede(PLASMASHELL)
            confere("plasmashell pede o nome", RESPOSTA[plasma.resposta], RESPOSTA[DONO])
            ilha = b.pede(opcoes)
            confere(f"ilha pede ({nome})", RESPOSTA[ilha.resposta], RESPOSTA[esperado])
            confere("dono continua sendo o plasmashell", b.dono() == plasma.unico, True)


def cenario_2():
    print("\n2. A ilha já é a dona (sem permitir troca) quando o plasmashell inicia; depois a ilha sai")
    for saida in SAIDAS:
        with Barramento() as b:
            ilha = b.pede(SEM_FILA)
            plasma = b.pede(PLASMASHELL)
            confere("plasmashell pede o nome", RESPOSTA[plasma.resposta], RESPOSTA[RECUSADO])
            confere("plasmashell ficou na fila", plasma.unico in b.fila(), False)
            b.encerra(ilha, saida)
            confere(f"dono depois de a ilha sair por {saida}", b.dono(), None)
            # Simulação de reiniciar o plasmashell: um processo novo repete o pedido.
            novo = b.pede(PLASMASHELL)
            confere("plasmashell reiniciado (simulado) pede o nome", RESPOSTA[novo.resposta], RESPOSTA[DONO])


def cenario_3():
    print("\n3. A ilha já é a dona permitindo troca quando o plasmashell inicia")
    with Barramento() as b:
        ilha = b.pede(SEM_FILA | PERMITE_TROCA)
        plasma = b.pede(PLASMASHELL)
        confere("plasmashell pede o nome", RESPOSTA[plasma.resposta], RESPOSTA[DONO])
        confere("dono passa a ser o plasmashell", b.dono() == plasma.unico, True)
        confere("ilha ficou na fila", ilha.unico in b.fila(), False)


def cenario_4():
    print("\n4. A ilha espera na fila (sem permitir troca); o plasmashell cai e é reiniciado")
    for saida in SAIDAS:
        with Barramento() as b:
            plasma = b.pede(PLASMASHELL)
            ilha = b.pede(0)
            confere("ilha pede com fila", RESPOSTA[ilha.resposta], RESPOSTA[NA_FILA])
            b.encerra(plasma, "falha (SIGKILL)")
            confere("com o plasmashell morto, a ilha vira dona", b.dono() == ilha.unico, True)
            novo = b.pede(PLASMASHELL)
            confere("plasmashell reiniciado (simulado) pede o nome", RESPOSTA[novo.resposta], RESPOSTA[RECUSADO])
            b.encerra(ilha, saida)
            confere(f"dono depois de a ilha sair por {saida}", b.dono(), None)


def cenario_5():
    print("\n5. A ilha espera na fila permitindo troca; o plasmashell cai e é reiniciado")
    with Barramento() as b:
        plasma = b.pede(PLASMASHELL)
        ilha = b.pede(PERMITE_TROCA)
        confere("ilha pede com fila", RESPOSTA[ilha.resposta], RESPOSTA[NA_FILA])
        b.encerra(plasma, "falha (SIGKILL)")
        confere("com o plasmashell morto, a ilha vira dona", b.dono() == ilha.unico, True)
        novo = b.pede(PLASMASHELL)
        confere("plasmashell reiniciado (simulado) pede o nome", RESPOSTA[novo.resposta], RESPOSTA[DONO])
        confere("dono volta a ser o plasmashell", b.dono() == novo.unico, True)
        confere("ilha continua na fila", ilha.unico in b.fila(), True)


if __name__ == "__main__":
    if len(sys.argv) == 4 and sys.argv[1] == "--papel":
        papel(sys.argv[2], int(sys.argv[3]))
    else:
        for cenario in (cenario_1, cenario_2, cenario_3, cenario_4, cenario_5):
            cenario()
        print(f"\n{'TUDO COMO ESPERADO' if not falhas else f'{falhas} FALHA(S)'}")
        sys.exit(1 if falhas else 0)
