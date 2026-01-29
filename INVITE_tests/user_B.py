#!/usr/bin/python3

from invite_header import *
USER_B = b"UserB"

def create_client():
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    sock.connect((HOST, PORT))
    fd = sock.fileno()
    print(f"UserB -> connexion établie : fd = {fd}")
    return sock

# Server communication with this function:
def recv_all(sock, timeout = TIMEOUT):
    """Lit tout ce qui est disponible pendant `timeout` secondes."""

    sock.setblocking(False)
    data = b"\033[36m"
    start = time.time()
    while True:
        try:
            chunk_of_bytes = sock.recv(1024)
            if chunk_of_bytes == b"\033[36m":
                break
            data += chunk_of_bytes + b"\033[36m"
        except BlockingIOError:
            pass
        if time.time() - start > timeout:
            break
    sock.setblocking(True)
    if (data == b"\033[36m"):
        data = b""
    return data.decode("utf-8")

#Commands sent to the server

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
    s.sendall(b"NICK " + USER_B + b"\r\n")
    buffer += recv_all(s, 1)
    s.sendall(b"USER " + USER_B + b" 0 * :" + USER_B + b"\r\n")
    buffer += recv_all(s, 1)
    return buffer

def join_a_channel(s):
    buffer = ""
    pending_msg = recv_all(s, 1)
    if (pending_msg != ""):
        buffer += "RECIEVED:\n" + pending_msg + "\n"
    buffer += ">> JOIN #existing_channel\n"
    s.sendall(b"JOIN #existing_channel\r\n")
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
    return buffer

def has_recieved_something(s):
    buffer = ""
    pending_msg = recv_all(s, 1)
    if (pending_msg != ""):
        buffer += "RECIEVED:\n" + pending_msg + "\n"
    return buffer

def channel_only_on_invitation(s):
    buffer = ""
    pending_msg = recv_all(s, 1)
    if (pending_msg != ""):
        buffer += "RECIEVED:\n" + pending_msg + "\n"
    buffer += ">> MODE #existing_channel +i\n"
    s.sendall(b"MODE #existing_channel +i\r\n")
    buffer += recv_all(s, 3)
    return buffer