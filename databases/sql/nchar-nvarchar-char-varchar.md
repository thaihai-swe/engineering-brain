---
status: learning
tags: [databases, sql]
updated: 2026-12
---

# NCHAR, NVARCHAR, CHAR, and VARCHAR
nchar/nvarchar store Unicode characters
char/varchar can not store Unicode characters
char and nchar are fixed-length which will reserve storage space for number of characters we specify even if we don't use up all that space
nchar and nvarchar take up twice as much storage space
compare nchar/nvarchar need to trim
