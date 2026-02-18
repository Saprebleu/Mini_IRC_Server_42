<i>
This project has been created as part of the 42 curriculum by Jeanne AYZATOVA, Raphael BATICLE and Dean GERHARD.
</i><br>
<h2>Description</h2>
<p>
  The goal of this project is to implement an Internet Relay Chat (IRC) server using the C++ 98 standard.<br>
  IRC was the first live chat people could use in the early nineties when the internet became a public domain.<br>
  IRC is also the ancestor of today's commonly used messaging apps such as <i>Whatsapp</i> or <i>Discord</i> with their channels or <i>groups</i>, operators, etc.<br>
  In order to create our own IRC server, we must address problems such as:<br>
  <ul>
    <li>handling numerous simultaneous connections to one server without overwhelming it with client requests.</li>
    <li>ensuring that our server can properly respond to all the new and already existing connexions.</li>
    <li>elaborating on a C++ architecture that allows our program to instantly access and modify information about channels, clients, their interactions, and the changes they bring.</li>
    <li>making our server compatible with an existing IRC client by responding to it coherently and in accordance with the IRC protocol.  
  </ul>
</p>
<h2>Prerequisites</h2>
<ul>
  <li><b>OS</b>: Ubuntu 22.04 LTS (or any Linux distribution based on Debian 11+</li>
  <li><b>Kernel</b>: 6.8.0‑90‑generic or newer</li>
  <li><b>Architecture</b>: x86‑64 (AMD64)</li>
  <li><b>RAM</b>: Minimum 2 GB (4 GB recommended)</li>
  <li><b>Disk space</b>: At least 200 MB free for installation</li>
  <li><b>Dependencies</b>:</li>
    <ul>
        <li><b>C/C++ compiler</b> – you can use either:
        <ul>
          <li>`clang++` (install via `sudo apt install clang`) <b>or</b>  
          <li>`g++` (provided by the `build-essential` meta‑package)
        </ul>
      <li>`make` – drives the build process (`sudo apt install make`)
      <li>`libc6-dev` – POSIX development headers (`sudo apt install libc6-dev`)
      <li>`libssl-dev` – OpenSSL development libraries (required if the code uses SSL/TLS)
      <li><b>Optional sanitizers</b> (used in the `debug` target) – `libasan6` for AddressSanitizer (`sudo apt install libasan6`)
      <li><b>irssi</b> – a terminal‑based IRC client, required for testing or interacting with the server.
    </ul>
</ul>
<p>Install version 1.2.3‑1ubuntu4 or newer (bash/shell):</p>

    sudo apt update
    sudo apt install irssi

<p>Verify the installed version</p>

```bash
irssi --version   # should report ≥ 1.2.3-1ubuntu4
```

> **Note:** The original Makefile references `clang++` via the `CC` variable, but you can replace it with `g++` without any changes to the source. Both compilers support C++98.

<h2>Instructions</h2>
<p>At the root of the project repository:</p>
<ul>
  <li>
    To create executable(s):<br>
    
    make

  </li>
  <li>
    To delete all the object files:
    
    make clean
  </li>
  <li>
    To delete all the object files and executable(s):
    
    make fclean
  </li>
  <li>
    To delete everything and re-create the executable(s):

    make re
  </li>
</ul>
<h3>Lounch the IRC server, at the root of the project</h3>

  ```bash
  ./ircserv <port> <password>
  ```
<h2>Resources</h2>
<p>How to use poll() for a multi-client server:</p>
https://www.ibm.com/docs/fr/i/7.6.0?topic=designs-using-poll-instead-select
<p>How does IRC protocol work:</p>
https://modern.ircdocs.horse/

