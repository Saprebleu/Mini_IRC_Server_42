#!/usr/bin/python3
from invite_header import *
USER_A = b"UserA"

def create_client():
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    sock.connect((HOST, PORT))
    fd = sock.fileno()
    print(f"UserA -> connexion établie : fd = {fd}")
    return sock

# Server communication with this function:

def recv_all(sock, timeout = TIMEOUT):
    """Lit tout ce qui est disponible pendant `timeout` secondes."""

    sock.setblocking(False)
    data = b"\033[33m"
    start = time.time()
    while True:
        try:
            chunk_of_bytes = sock.recv(200)
            if chunk_of_bytes == b"\033[33m":
                break
            data += chunk_of_bytes + b"\033[33m"
        except BlockingIOError:
            pass
        if time.time() - start > timeout:
            break
    sock.setblocking(True)
    if (data == b"\033[33m"):
        data = b""
    return data.decode("utf-8")

#Commands sent to the server:

def authentification(s):
    buffer = ""
    pending_msg = recv_all(s, 1)
    if (pending_msg != ""):
        buffer += "RECIEVED:\n" + pending_msg + "\n"
    buffer += ">> CAP LS\n"
    s.sendall(b"CAP LS\r\n")
    buffer += recv_all(s, 1)
    buffer += ">> PASS\n"
    s.sendall(b"PASS " + PASSWORD + b"\r\n")
    buffer += recv_all(s, 1)
    buffer += ">> NICK / USER\n"
    s.sendall(b"NICK " + USER_A + b"\r\n")
    buffer += recv_all(s, 1)
    s.sendall(b"USER " + USER_A + b" 0 * :" + USER_A + b"\r\n")
    buffer += recv_all(s, 1)
    return buffer

def invite_unknown_to_nonexisting(s):
    buffer = ""
    pending_msg = recv_all(s, 1)
    if (pending_msg != ""):
        buffer += "RECIEVED:\n" + pending_msg + "\n"
    buffer += ">> INVITE non_existing_user into #non_existing_channel\n"
    s.sendall(b"INVITE non_existing_user #non_existing_channel\r\n")
    buffer += recv_all(s, 1)
    return buffer

def invite_uknown_to_existing(s):
    buffer = ""
    pending_msg = recv_all(s, 1)
    if (pending_msg != ""):
        buffer += "RECIEVED:\n" + pending_msg + "\n"
    buffer += ">> INVITE non_existing_user into #existing_channel\n"
    s.sendall(b"INVITE non_existing_user #existing_channel\r\n")
    buffer += recv_all(s, 1)
    return buffer

def invite_known_to_existing(s):
    buffer = ""
    pending_msg = recv_all(s, 1)
    if (pending_msg != ""):
        buffer += "RECIEVED:\n" + pending_msg + "\n"
    buffer += ">> INVITE UserC into #existing_channel\n"
    s.sendall(b"INVITE UserC #existing_channel\r\n")
    buffer += recv_all(s, 1)
    buffer += ">> JOIN #existing_channel\n"
    s.sendall(b"JOIN #existing_channel\r\n")
    buffer += recv_all(s, 1)
    buffer += ">> INVITE UserC into #existing_channel\n"
    s.sendall(b"INVITE UserC #existing_channel\r\n")
    buffer += recv_all(s, 1)
    return buffer

def has_recieved_something(s):
    buffer = ""
    pending_msg = recv_all(s, 1)
    if (pending_msg != ""):
        buffer += "RECIEVED:\n" + pending_msg + "\n"
    return buffer
