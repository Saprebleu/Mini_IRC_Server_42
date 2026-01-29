#!/usr/bin/python3
from invite_header import time
import user_A
import user_B
import user_C

def print_A_output(string):
    print(f"\033[33mUser A:\n\n{string}\033[37m")

def print_B_output(string):
    print(f"\033[36mUser B:\n\n{string}\033[37m")

def print_C_output(string):
    print(f"\033[95mUser C:\n\n{string}\033[37m")


try:
    s_A = user_A.create_client()
    s_B = user_B.create_client()
    s_C = user_C.create_client()
    print("")
    # time.sleep(6)
    print_A_output(user_A.authentification(s_A))
    print_B_output(user_B.authentification(s_B))
    print_A_output(user_A.invite_unknown_to_nonexisting(s_A))
    print_B_output(user_B.join_a_channel(s_B))
    print_A_output(user_A.invite_uknown_to_existing(s_A))
    print_B_output(user_B.invite_uknown_to_existing(s_B))
    print_C_output(user_C.authentification(s_C))
    print_A_output(user_A.invite_known_to_existing(s_A))
    print_B_output(user_B.has_recieved_something(s_B))
    print_C_output(user_C.has_recieved_something(s_C))
    print_B_output(user_B.channel_only_on_invitation(s_B))
    print_A_output(user_A.invite_known_to_existing(s_A))
    print_C_output(user_C.has_recieved_something(s_C))
    # C tries to join
    print_C_output(user_C.join_a_channel(s_C))

    print_B_output(user_B.invite_known_to_existing(s_B))
    print_A_output(user_A.has_recieved_something(s_A))
    print_C_output(user_C.has_recieved_something(s_C))
    print_C_output(user_C.join_a_channel(s_C))
    print_A_output(user_A.has_recieved_something(s_A))
    print_B_output(user_B.has_recieved_something(s_B))





    s_A.close()
    s_B.close()
    s_C.close()
except ConnectionRefusedError:
    print("ERROR: couldn't connect to the server.")
except BrokenPipeError:
    print("ERROR: the server got unavailable.")