---
Tags:
---
# transaction-outbox-pattern
> [!note]+ Workflow
> 1. App insert data to OUTBOX table
> 2. Background service pending events
>     1. Group event by types / topic name
>     2. Split to channel
>     3. Publish batch (tracing)
> 3. Consume message

> [!note]+ Issue when use single thread for event message publishing
> If 1 message failed to be published to Kafka, the rest of messages will be stuck
> 
> Need to apply channel pattern to group event by event type and they are published through multiple channels (threads)
> 
> > [!note]+ Topic order
> > Channel1: a1, a2, c1,c2, a3, a4
> > 
> > Channel2: b1, b2, b3
> > 
> 
> > [!note]+ Topic don't need order
> > Channel1: a1, a2, c1,c2, a3, a4
> > 
> > Channel2: b1,a2,a3, b2, b3