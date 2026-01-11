<H1>Testing MiniIRCd Commands</H1>
<H2>Reference Client : IRSSI (1.4.5)</H2>
<H3>Commands that IRSSI sends automatically :</H3>
<p>CAP, WHO, WHOIS, PING.</p>
<H3>User Commands (to test) :</H3>
<p>PASS, NICK, USER, JOIN, PRIVMSG, PART, QUIT<br>
  OPER, MODE k/l/o/t, KICK, INVITE, TOPIC, KILL.
</p>
<H3>IRSSI already corrects some errors :</H3>
<p><b>"Most IRC servers limit messages to 512 bytes in length, including the trailing CR-LF characters"</b></p>
<p><pre>        -> but when actually trying with a very long name of channel to join as example (800 bytes),<br>
           every IRC server will indeed create this channel with this exact name. So this limitation seems not factual.</pre></p>
<p>/❗​\ IMPLEMENT the <b>welcome sequence</b> 001-005</p>
<p>&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;<b>The welcome sequence</b> tells the client what is the maximum length for nicknames, channel names...</p>
<p>&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;Then IRSSI will not send commands that have exceeded these restrictions.</p><br>
<p>/❗​\ IRSSI doesn't send commands with not enough parameters : JOIN, PRIVMSG, PART ...</p>
<p>/❗​\ IRSSI ignores unexpected parameters, and executes commands like QUIT that don't need them.</p><br>
<H3>Some details :</H3>
<p>• PASS : once the user is connected to the server, IRSSI doesn't recognize this command.</p>
<p>• NICK : if no nickname is provided, IRSSI shows the actual one.</p>
<p>• USER : once the user is authenticated, IRSSI transforms it into USERHOST command (not implemented).</p>
<p>• JOIN : </p>
<p><pre>         Correct syntax : <b>/join channel,channel2 key1,(key2)</b> OR <b>/join channel (eventual key)</b></pre></p>
<p><pre>         -> if one channel name is empty it is replaced by '#', because '#' is added automatically<br>
            (when it is not written already).</pre></p>
<p><pre>         -> a space is only used to separate channel names with keys,
            if there are more spaces than needed, all of the following is ignored.</pre></p>
<p>• MSG : IRSSI doesn't send this command if it hasn't at least 2 arguments. But otherwise, it transforms it into PRIVMSG command.</p>
<p>• PART : if the user types "/part " without following with a word starting whith "#", IRSSI will consider that he wants to quit the channel<br>&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;the terminal shows.</p>
<p><pre>         Correct syntax : <b>/part #channel(,#channel2,...) reason</b></pre></p>
<p><pre>         -> same reason for all the channels</pre><pre>
         -> if one channel name is empty it is replaced by '#', because '#' is added automatically<br>
            (when it is not written already).</pre></p>
<p>• MODE : IRSSI doesn't send this command to the server if no argument is provided.</p>
<p>• KICK : IRSSI doesn't send this command to the server if no argument is provided.</p>
<p>• INVITE : IRSSI doesn't send this command to the server if no argument is provided.</p>
<p>• TOPIC : if no argument is provided : IRSSI shows the actual topic of the channel (on the concerned channel stream).</p>
<p>• OPER : requires 2 arguments : <b>server name</b> & <b>password</b>. If there are less than 2, IRSSI will ask the user to type the password,<br>
  &nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;then sends the command to the server.</p>
<p>• KILL : IRSSI doesn't send this command to the server if no argument is provided.</p>
<p>• QUIT : IRSSI doesn't care if arguments are given to this command.</p>
<H3>➡️​ Tests to apply to the MiniIRC Server :</H3>

<br><br>
