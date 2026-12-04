# About: Changes tab

The About dialog has Credits and Licence. A third tab, Changes, was removed because it showed
commit-style development notes, which are not a changelog for users.

It comes back when there is a hand-written, user-facing changelog to put in it (short, plain
sentences about what changed for the person using the launcher). Do not generate it from commits:
that is how the tab ended up unreadable. To restore it, add "Changes" to the tab names in
`launcher/ui/dialogs/AboutDialog.cpp` and add a page that renders that file.
