---
status: learning
tags: [system-design, architecture]
updated: 2026-12
---

# Dead Letter Queue (DLQ)
|   | STO  Stop on Error | DLQ |
| --- | --- | --- |
| Definition | Retry the failed message automatically until the error is resolved. Other messages will be tucked in partition/queue | Send error message to other topic then continue processing other messages |
| Adv | - Message is order<br>- Topic lag will increase, get attention quickly<br>- Avoid stressing the system if the error is hardware/network-related<br> | Allow the consumer to move to the next messages  |
| DisAdv | The rest of the messages have to wait until the error is resolved<br>- Manual intervention resumes the process | -Message order is not preserved, the consumer will not know it is missing a message<br>- Error may be ignored/ lost |
