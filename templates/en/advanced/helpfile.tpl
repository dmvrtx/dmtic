
DM Tic area manager help

Use the area manager to subscribe to or unsubscribe from file echoes,
and to request information.

To do so, send a message to DMTic (or AllFix). In the "Subj:" field,
enter your password.

Put your area manager commands in the message body.

Available commands:

+<areatag>   -- subscribe to the <areatag> file echo
-<areatag>   -- unsubscribe from the <areatag> file echo
%HELP        -- get this help text
%LIST        -- get the full list of file echoes
%INFO        -- get information about your node and its subscriptions
%PAUSE       -- go passive (keep subscriptions but stop receiving
                files)
%RESUME      -- resume file delivery

Example message:
───────────────────────────────────────────────────────────────────────────
From: DM Rabbit                      2:5030/385.14
To:   DMTic                          2:5030/385
Subj: PASSWORD
───────────────────────────────────────────────────────────────────────────
%Help
%List
+TEST
--- timEd 1.01
───────────────────────────────────────────────────────────────────────────
