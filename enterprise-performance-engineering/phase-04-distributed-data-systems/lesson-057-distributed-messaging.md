# **Lesson 57 — Distributed Messaging Architecture**

**Phase 04 — Distributed Data Systems & Architecture**

Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum

| Learning dimension   | Scope                                                                 |
| -------------------- | --------------------------------------------------------------------- |
| Lesson               | 57 of 104                                                             |
| Phase                | 13 of 14 lessons                                                      |
| Previous lesson      | Distributed Caching Architecture                                      |
| Implementation       | BankDDS v0.12 → v0.13                                                 |
| Primary technologies | Kafka, RabbitMQ, Pulsar, NATS JetStream, Redis Streams                |
| Cloud technologies   | Azure Service Bus, Event Hubs, AWS SQS/SNS, Google Cloud Pub/Sub      |
| Programming          | Python, C#, SQL                                                       |
| Banking focus        | Payment orchestration, durable messaging, idempotency, reconciliation |
| Learning standard    | 16 sections, no knowledge assessment                                  |

The central engineering principle of this lesson is:

**Reliable message delivery and reliable business transaction execution are two different guarantees.**

A broker can successfully deliver a payment command without the payment being successfully posted. A payment can also be successfully posted while its acknowledgement is lost, causing the same command to be delivered again.

Understanding this distinction is fundamental to designing distributed financial systems.

## **1. Distributed messaging fundamentals**

### **1.1 Synchronous versus asynchronous communication**

In synchronous communication, the caller generally waits for a response from the receiving service.

DatabasePayment ServicePayment APIDatabasePayment ServicePayment API#chatgpt-mermaid-\_r_be8\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_be8\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_be8\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_be8\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_be8\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_be8\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_be8\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_be8\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_be8\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_be8\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_be8\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_be8\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_be8\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_be8\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_be8\_ p{margin:0;}#chatgpt-mermaid-\_r_be8\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_be8\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_be8\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_be8\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_be8\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_be8\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_be8\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_be8\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_be8\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_be8\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_be8\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_be8\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_be8\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_be8\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_be8\_ .labelText,#chatgpt-mermaid-\_r_be8\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_be8\_ .loopText,#chatgpt-mermaid-\_r_be8\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_be8\_ .sectionTitle,#chatgpt-mermaid-\_r_be8\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_be8\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_be8\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_be8\_ .noteText,#chatgpt-mermaid-\_r_be8\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_be8\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_be8\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_be8\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_be8\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_be8\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_be8\_ .actor-man circle,#chatgpt-mermaid-\_r_be8\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_be8\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_be8\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_be8\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_be8\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_be8\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_be8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_be8\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_be8\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_be8\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_be8\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_be8\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_be8\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_be8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_be8\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_be8\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_be8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_be8\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_be8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_be8\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Authorize paymentExecute transactionCommit resultAuthorization response

The availability and latency of the receiving service directly affect the caller.

Asynchronous communication introduces an intermediary that can retain work until a consumer is ready.

DatabasePayment WorkerMessage BrokerPayment APIDatabasePayment WorkerMessage BrokerPayment API#chatgpt-mermaid-\_r_bef\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bef\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bef\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bef\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_bef\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bef\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bef\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bef\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bef\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bef\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bef\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bef\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bef\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bef\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bef\_ p{margin:0;}#chatgpt-mermaid-\_r_bef\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_bef\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bef\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bef\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_bef\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bef\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_bef\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_bef\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_bef\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_bef\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bef\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_bef\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_bef\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_bef\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_bef\_ .labelText,#chatgpt-mermaid-\_r_bef\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_bef\_ .loopText,#chatgpt-mermaid-\_r_bef\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_bef\_ .sectionTitle,#chatgpt-mermaid-\_r_bef\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_bef\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_bef\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_bef\_ .noteText,#chatgpt-mermaid-\_r_bef\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_bef\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_bef\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_bef\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_bef\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_bef\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_bef\_ .actor-man circle,#chatgpt-mermaid-\_r_bef\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_bef\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_bef\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_bef\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bef\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bef\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bef\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bef\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bef\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bef\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bef\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bef\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_bef\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bef\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bef\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bef\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bef\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bef\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bef\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bef\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Payment is not necessarily completedPublish payment commandPublication acknowledgementDeliver commandExecute authoritative transactionCommit resultAcknowledge processing

The publication acknowledgement confirms only the broker's applicable acceptance contract.

### **1.2 Dimensions of decoupling**

| Dimension                  | Meaning                                                       |
| -------------------------- | ------------------------------------------------------------- |
| Temporal decoupling        | Producer and consumer need not operate simultaneously         |
| Spatial decoupling         | Producer need not know the consumer's network address         |
| Synchronization decoupling | Producer need not wait for business processing                |
| Capacity decoupling        | Broker absorbs temporary differences in processing rates      |
| Deployment decoupling      | Services can evolve independently within compatible contracts |

Messaging does not eliminate coupling. It replaces direct invocation coupling with message-schema, ordering, delivery and operational dependencies.

### **1.3 Queues versus topics**

### **Point-to-point queue**

Competing consumers share work. A message is normally assigned to one worker at a time, although redelivery can occur.

### **Publish-subscribe topic**

Independent subscriptions or consumer groups can process the same published event.

### **1.4 Messaging communication patterns**

| Pattern                      | Purpose                              | Banking example             |
| ---------------------------- | ------------------------------------ | --------------------------- |
| Point-to-point               | Distribute work                      | Payment processing          |
| Publish-subscribe            | Distribute facts                     | Payment posted event        |
| Competing consumers          | Parallel processing                  | Fraud feature calculation   |
| Request-reply                | Asynchronous request and response    | External settlement inquiry |
| Event notification           | Notify consumers of a change         | Customer profile changed    |
| Event-carried state transfer | Include relevant changed state       | Updated customer projection |
| Command messaging            | Request a specific action            | Reserve available funds     |
| Event sourcing               | Persist authoritative domain history | Account transaction events  |
| Stream processing            | Continuously process event sequences | Real-time fraud analytics   |

### **1.5 Commands versus events**

A command expresses an intention.

```json
{
  "type": "AuthorizePayment",
  "paymentId": "PAY-1001",
  "amountMinor": 75000,
  "currency": "SGD"
}
```

An event expresses a fact that has already occurred within its authoritative boundary.

```json
{
  "type": "PaymentAuthorized",
  "paymentId": "PAY-1001",
  "amountMinor": 75000,
  "currency": "SGD",
  "authorizationVersion": 42
}
```

A command can be rejected. A correctly recorded historical event should not be rewritten merely because a later business operation reverses its effect.

### **1.6 Message envelopes**

A production message generally requires metadata beyond the business payload.

```json
{
  "messageId": "MSG-100001",
  "correlationId": "PAY-1001",
  "causationId": "CMD-1001",
  "idempotencyKey": "authorize:PAY-1001",
  "type": "PaymentAuthorized",
  "schemaVersion": 2,
  "source": "payment-service",
  "sourceHistory": "payments-history-01",
  "partitionKey": "ACCOUNT-1001",
  "aggregateVersion": 42,
  "occurredAt": "2026-12-26T12:00:00Z",
  "payload": {
    "amountMinor": 75000,
    "currency": "SGD"
  }
}
```

| Identity          | Responsibility                                             |
| ----------------- | ---------------------------------------------------------- |
| Message ID        | Identifies a published message                             |
| Correlation ID    | Connects a business workflow                               |
| Causation ID      | Identifies the preceding triggering operation              |
| Idempotency key   | Identifies a business effect that must not be repeated     |
| Partition key     | Defines routing and ordering scope                         |
| Aggregate version | Identifies domain-state progression                        |
| Source history    | Prevents invalid comparisons across incompatible histories |

These identities should not be treated as interchangeable.

### **1.7 Message lifecycle**

\#chatgpt-mermaid-\_r_bf8\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bf8\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bf8\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bf8\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_bf8\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bf8\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bf8\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bf8\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bf8\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bf8\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bf8\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bf8\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bf8\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bf8\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bf8\_ p{margin:0;}#chatgpt-mermaid-\_r_bf8\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bf8\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bf8\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bf8\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bf8\_ .label text,#chatgpt-mermaid-\_r_bf8\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bf8\_ .node rect,#chatgpt-mermaid-\_r_bf8\_ .node circle,#chatgpt-mermaid-\_r_bf8\_ .node ellipse,#chatgpt-mermaid-\_r_bf8\_ .node polygon,#chatgpt-mermaid-\_r_bf8\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_bf8\_ .rough-node .label text,#chatgpt-mermaid-\_r_bf8\_ .node .label text,#chatgpt-mermaid-\_r_bf8\_ .image-shape .label,#chatgpt-mermaid-\_r_bf8\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bf8\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bf8\_ .rough-node .label,#chatgpt-mermaid-\_r_bf8\_ .node .label,#chatgpt-mermaid-\_r_bf8\_ .image-shape .label,#chatgpt-mermaid-\_r_bf8\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bf8\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bf8\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bf8\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bf8\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_bf8\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_bf8\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bf8\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bf8\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bf8\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_bf8\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_bf8\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bf8\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bf8\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bf8\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bf8\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bf8\_ .icon-shape,#chatgpt-mermaid-\_r_bf8\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bf8\_ .icon-shape p,#chatgpt-mermaid-\_r_bf8\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_bf8\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bf8\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bf8\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bf8\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bf8\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_bf8\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bf8\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bf8\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bf8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bf8\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bf8\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bf8\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bf8\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bf8\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_bf8\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bf8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bf8\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bf8\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bf8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bf8\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bf8\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bf8\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bf8\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bf8\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bf8\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bf8\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_bf8\_ .node rect,#chatgpt-mermaid-\_r_bf8\_ .node circle,#chatgpt-mermaid-\_r_bf8\_ .node ellipse,#chatgpt-mermaid-\_r_bf8\_ .node polygon,#chatgpt-mermaid-\_r_bf8\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bf8\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bf8\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bf8\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bf8\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bf8\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}CreatedPublishedPersistedDeliveredProcessingBusiness commitAcknowledgedRetryDead-letter

Every transition introduces a potential failure boundary. A robust architecture defines how each uncertain outcome is resolved.

## **2. Mathematical foundations of messaging systems**

### **2.1 Throughput and bandwidth**

Let:

\\[ \lambda= \text{incoming messages per second} \\]

\\[ S=\text{average serialized message size} \\]

The logical ingress bandwidth is:

\\[ B=\lambda S \\]

Consider an enterprise banking platform publishing 50,000 messages/s with an average message size of 2 KiB.

\\[ B=50,000\times2048 =102.4\ MB/s \\]

With replication factor three, the aggregate logical storage write volume is approximately:

\\[ B\_{storage}=3B=307.2\ MB/s \\]

This excludes protocol overhead, indexes, compression, filesystem amplification and acknowledgement traffic.

### **2.2 Retention capacity**

\\[ Storage=\lambda S T R C \\]

Where \\(T\\) is retention duration, \\(R\\) is replication factor and \\(C\\) is the compressed-to-original size ratio.

For seven-day retention and 50% compression:

| Component                          | Value     |
| ---------------------------------- | --------- |
| Message rate                       | 50,000/s  |
| Average message size               | 2 KiB     |
| Daily logical volume               | 8.847 TB  |
| Seven-day logical volume           | 61.932 TB |
| Replication factor                 | 3         |
| Compression ratio                  | 0.5       |
| Estimated physical payload storage | 92.897 TB |

Additional capacity is required for indexes, segment retention granularity, temporary files, rebalancing and operational headroom.

### **2.3 Queue growth**

Let \\(\mu\\) represent consumer processing capacity.

\\[ \frac{dQ}{dt}=\lambda-\mu \\]

If producers publish 50,000 messages/s while consumers process only 35,000 messages/s:

\\[ \Delta Q=15,000\ messages/s \\]

After one hour:

\\[ Q=54,000,000\ messages \\]

At 2 KiB per message, that represents approximately 110.6 GB of logical backlog.

### **2.4 Backlog recovery**

If the system continues receiving messages during recovery:

\\[ T\_{recovery}=\frac{Q}{\mu-\lambda} \\]

Recovery is possible only when processing capacity exceeds the ongoing arrival rate.

### **Interactive messaging backlog model**

Incoming messages/s

**50,000**

Consumer capacity/s

**80,000**

Existing backlog

**54 million**

Net drain rate

# **30,000/s**

Estimated recovery time

# **30.0 min**

Constant-rate analytical model. Actual recovery depends on partition skew, retries, storage and downstream capacity.

### **2.5 Little's Law**

For a stable system:

\\[ L=\lambda W \\]

Where:

- \\(L\\): average number of messages in the system.
- \\(\lambda\\): average effective throughput.
- \\(W\\): average residence time.

At 20,000 messages/s and an average processing residence time of 250 ms:

\\[ L=20,000\times0.25=5,000 \\]

Approximately 5,000 messages are in flight on average.

This is a useful starting point for consumer concurrency, memory sizing and prefetch configuration.

### **2.6 Partition capacity**

If each partition can sustainably process \\(\mu_p\\) messages/s:

\\[ P\_{minimum}= \left\lceil\frac{\lambda}{\mu_p}\right\rceil \\]

For 120,000 messages/s and 8,000 messages/s per partition:

\\[ P\_{minimum}=15 \\]

With a target utilization of 70%:

\\[ P= \left\lceil\frac{120000}{8000\times0.7}\right\rceil =22 \\]

The calculation assumes reasonably balanced traffic.

### **2.7 Partition skew**

Suppose one partition receives 35% of total traffic and supports 10,000 messages/s.

\\[ \lambda\_{max}\leq\frac{10000}{0.35} =28,571/s \\]

Even if the remaining partitions have substantial spare capacity, the hot partition limits the workload.

04K8K12K16KP0P1P2P3P4P5P6P7

P0 is overloaded if its processing ceiling is 10,000 messages/s. Adding consumers to unrelated partitions does not resolve that ordering-domain bottleneck.

### **2.8 Batching efficiency**

Suppose each publication incurs fixed overhead \\(F\\), and each message incurs variable overhead \\(V\\).

For batch size \\(n\\):

\\[ Cost\_{per-message}=\frac{F}{n}+V \\]

Assume fixed overhead of 0.8 ms and per-message processing of 0.02 ms.

| Batch size | Amortized cost/message |
| ---------- | ---------------------- |
| 1          | 0.820 ms               |
| 10         | 0.100 ms               |
| 100        | 0.028 ms               |
| 1,000      | 0.0208 ms              |

Batching improves throughput but may increase waiting latency, memory usage and retry scope.

### **2.9 Retry amplification**

If each independent attempt has failure probability \\(p\\), with at most \\(n\\) attempts:

\\[ E[A]=\sum\_{i=0}^{n-1}p^i =\frac{1-p^n}{1-p} \\]

For three attempts:

| Failure probability | Expected attempts |
| ------------------- | ----------------- |
| 1%                  | 1.0101            |
| 10%                 | 1.11              |
| 50%                 | 1.75              |
| 90%                 | 2.71              |

Real failures are frequently correlated. During a downstream outage, repeated immediate retries can produce much worse behavior than this independent-failure model suggests.

### **2.10 Exponential backoff**

\\[ D_i=\min(D\_{max},D_0 2^i) \\]

Full jitter selects a random delay between zero and the calculated cap.

```python
import random

def retry_delay(attempt, base=0.5, cap=60):
    maximum = min(cap, base * 2 ** attempt)
    return random.uniform(0, maximum)
```

Retry scheduling must also consider business deadlines and message validity.

### **2.11 Acknowledgement latency**

A replicated publication may require:

\\[ L\_{ack}\approx L\_{client-network} +L\_{leader-queue} +L\_{append} +L\_{required-replication} +L\_{response} \\]

The replication term depends on the broker's acknowledgement contract. It is not universally equivalent to waiting for a majority or performing an `fsync` on every replica.

### **2.12 End-to-end event latency**

\\[ L\_{e2e}= L\_{capture} +L\_{publish} +L\_{queue} +L\_{consume} +L\_{business} +L\_{ack} \\]

A broker reporting 2 ms publication latency does not establish that a payment workflow completes in 2 ms.

Queue residence time can dominate end-to-end latency during overload.

## **3. Durable broker architecture**

### **3.1 Logical architecture**

\#chatgpt-mermaid-\_r_bia\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bia\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bia\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bia\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_bia\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bia\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bia\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bia\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bia\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bia\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bia\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bia\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bia\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bia\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bia\_ p{margin:0;}#chatgpt-mermaid-\_r_bia\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bia\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bia\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bia\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bia\_ .label text,#chatgpt-mermaid-\_r_bia\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bia\_ .node rect,#chatgpt-mermaid-\_r_bia\_ .node circle,#chatgpt-mermaid-\_r_bia\_ .node ellipse,#chatgpt-mermaid-\_r_bia\_ .node polygon,#chatgpt-mermaid-\_r_bia\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_bia\_ .rough-node .label text,#chatgpt-mermaid-\_r_bia\_ .node .label text,#chatgpt-mermaid-\_r_bia\_ .image-shape .label,#chatgpt-mermaid-\_r_bia\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bia\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bia\_ .rough-node .label,#chatgpt-mermaid-\_r_bia\_ .node .label,#chatgpt-mermaid-\_r_bia\_ .image-shape .label,#chatgpt-mermaid-\_r_bia\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bia\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bia\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bia\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bia\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_bia\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_bia\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bia\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bia\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bia\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_bia\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_bia\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bia\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bia\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bia\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bia\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bia\_ .icon-shape,#chatgpt-mermaid-\_r_bia\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bia\_ .icon-shape p,#chatgpt-mermaid-\_r_bia\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_bia\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bia\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bia\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bia\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bia\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_bia\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bia\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bia\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bia\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bia\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bia\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bia\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bia\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bia\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_bia\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bia\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bia\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bia\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bia\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bia\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bia\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bia\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bia\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bia\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bia\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bia\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_bia\_ .node rect,#chatgpt-mermaid-\_r_bia\_ .node circle,#chatgpt-mermaid-\_r_bia\_ .node ellipse,#chatgpt-mermaid-\_r_bia\_ .node polygon,#chatgpt-mermaid-\_r_bia\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bia\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bia\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bia\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bia\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bia\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ProducersBroker ingressRouting and partitioningPartition 0Partition 1Partition 2Persistent logPersistent logPersistent logConsumer group AConsumer group BMetadata control plane

A production broker usually separates its data plane from its metadata and coordination control plane.

### **3.2 Append-only logs**

A partitioned log stores messages in a logical sequence.

P0

0

M00

1

M01

2

M02

3

M03

4

M04

5

M05

P1

0

M10

1

M11

2

M12

3

M13

4

M14

5

M15

P2

0

M20

1

M21

2

M22

3

M23

4

M24

5

M25

Offsets are partition-local. Offset 3 in P0 has no inherent global ordering relationship with offset 3 in P1.

Append-oriented storage provides efficient sequential writes and supports independent consumer progress.

### **3.3 Log segments**

A large partition is commonly divided into segments.

```plaintext
partition-000/
├── 00000000000000000000.log
├── 00000000000000000000.index
├── 00000000000000000000.timeindex
├── 00000000000000100000.log
├── 00000000000000100000.index
├── 00000000000000100000.timeindex
└── 00000000000000200000.log
```

Segment names can encode base offsets. A sparse offset index helps locate a nearby physical position, after which the broker scans records to the desired offset.

The exact file structure is broker- and version-dependent.

### **3.4 Offset semantics**

An offset is an ordering position within a particular log partition.

It is not necessarily a byte address, timestamp, globally unique message ID or business transaction identifier.

A consumer checkpoint commonly represents the next offset to consume.

```plaintext
Processed: 0, 1, 2, 3
Checkpoint: 4
Next delivery: 4
```

Committing offset 6 after processing only offset 4 can silently skip offset 5.

### **3.5 Consumer groups**

Independent consumer groups maintain independent progress.

### **One log, three independent consumers**

0

1

2

3

4

5

6

7

8

9

Cache invalidation

Next offset 9

Fraud detection

Next offset 7

Regulatory reporting

Next offset 4

One slow group need not prevent another group from progressing, provided the broker retains the required messages.

### **3.6 Retention versus log compaction**

| Mechanism            | Purpose                                         |
| -------------------- | ----------------------------------------------- |
| Time-based retention | Remove data older than a configured duration    |
| Size-based retention | Bound retained log volume                       |
| Log compaction       | Preserve relevant latest keyed records          |
| Tombstones           | Represent logical deletion in compacted streams |
| Consumer checkpoint  | Track consumption progress                      |

Kafka-style log compaction is asynchronous. It does not immediately guarantee that only one record exists for each key.

A compacted topic should not automatically be treated as a complete immutable financial audit history.

### **3.7 Retention gaps**

Suppose a consumer's checkpoint is 1,000, but the earliest retained offset is 5,000.

The consumer has lost access to a portion of its required history.

Possible recovery strategies include restoring an authoritative snapshot, rebuilding the projection or retrieving archived events.

Silently jumping to the latest offset can permanently omit financial effects.

### **3.8 Backpressure and flow control**

\#chatgpt-mermaid-\_r_bk7\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bk7\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bk7\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bk7\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_bk7\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bk7\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bk7\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bk7\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bk7\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bk7\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bk7\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bk7\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bk7\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bk7\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bk7\_ p{margin:0;}#chatgpt-mermaid-\_r_bk7\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bk7\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bk7\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bk7\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bk7\_ .label text,#chatgpt-mermaid-\_r_bk7\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bk7\_ .node rect,#chatgpt-mermaid-\_r_bk7\_ .node circle,#chatgpt-mermaid-\_r_bk7\_ .node ellipse,#chatgpt-mermaid-\_r_bk7\_ .node polygon,#chatgpt-mermaid-\_r_bk7\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_bk7\_ .rough-node .label text,#chatgpt-mermaid-\_r_bk7\_ .node .label text,#chatgpt-mermaid-\_r_bk7\_ .image-shape .label,#chatgpt-mermaid-\_r_bk7\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bk7\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bk7\_ .rough-node .label,#chatgpt-mermaid-\_r_bk7\_ .node .label,#chatgpt-mermaid-\_r_bk7\_ .image-shape .label,#chatgpt-mermaid-\_r_bk7\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bk7\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bk7\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bk7\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bk7\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_bk7\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_bk7\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bk7\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bk7\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bk7\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_bk7\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_bk7\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bk7\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bk7\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bk7\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bk7\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bk7\_ .icon-shape,#chatgpt-mermaid-\_r_bk7\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bk7\_ .icon-shape p,#chatgpt-mermaid-\_r_bk7\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_bk7\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bk7\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bk7\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bk7\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bk7\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_bk7\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bk7\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bk7\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bk7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bk7\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bk7\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bk7\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bk7\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bk7\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_bk7\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bk7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bk7\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bk7\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bk7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bk7\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bk7\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bk7\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bk7\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bk7\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bk7\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bk7\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_bk7\_ .node rect,#chatgpt-mermaid-\_r_bk7\_ .node circle,#chatgpt-mermaid-\_r_bk7\_ .node ellipse,#chatgpt-mermaid-\_r_bk7\_ .node polygon,#chatgpt-mermaid-\_r_bk7\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bk7\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bk7\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bk7\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bk7\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bk7\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ProducerBounded broker bufferConsumerBounded downstreamconcurrencyDatabaseCapacity signalPause or reduce fetchThrottle or reject

A queue absorbs temporary rate differences. It cannot sustainably solve an indefinite capacity deficit.

Unbounded buffers merely postpone the failure until memory, disk or business deadlines are exhausted.

## **4. Delivery guarantees and business correctness**

### **4.1 At-most-once delivery**

A message may be lost, but the delivery mechanism does not intentionally redeliver it.

One implementation acknowledges before processing.

```plaintext
Receive → Acknowledge → Execute business operation
```

A crash after acknowledgement but before execution loses the work.

### **4.2 At-least-once delivery**

A message is retried when processing acknowledgement is absent, subject to the system's retention and availability assumptions.

```plaintext
Receive → Execute business operation → Acknowledge
```

A crash after business commit but before acknowledgement can cause duplicate processing.

### **4.3 Exactly-once processing boundaries**

Exactly-once processing is meaningful only when its scope is defined.

Examples include:

- Exactly-once broker append within a producer deduplication contract.
- Atomic consume-transform-produce within a supported broker transaction.
- Exactly-once local database effects using a transactional inbox.
- End-to-end business idempotency using stable identities and authoritative reconciliation.

These are different guarantees.

### **4.4 The lost acknowledgement problem**

The broker cannot infer whether the first business transaction committed merely from the absence of an acknowledgement.

### **4.5 Transactional inbox**

The transactional inbox records a processed message identity in the same database transaction as its business effect.

\#chatgpt-mermaid-\_r_bkn\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bkn\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bkn\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bkn\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_bkn\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bkn\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bkn\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bkn\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bkn\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bkn\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bkn\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bkn\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bkn\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bkn\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bkn\_ p{margin:0;}#chatgpt-mermaid-\_r_bkn\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bkn\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bkn\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bkn\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bkn\_ .label text,#chatgpt-mermaid-\_r_bkn\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bkn\_ .node rect,#chatgpt-mermaid-\_r_bkn\_ .node circle,#chatgpt-mermaid-\_r_bkn\_ .node ellipse,#chatgpt-mermaid-\_r_bkn\_ .node polygon,#chatgpt-mermaid-\_r_bkn\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_bkn\_ .rough-node .label text,#chatgpt-mermaid-\_r_bkn\_ .node .label text,#chatgpt-mermaid-\_r_bkn\_ .image-shape .label,#chatgpt-mermaid-\_r_bkn\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bkn\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bkn\_ .rough-node .label,#chatgpt-mermaid-\_r_bkn\_ .node .label,#chatgpt-mermaid-\_r_bkn\_ .image-shape .label,#chatgpt-mermaid-\_r_bkn\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bkn\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bkn\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bkn\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bkn\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_bkn\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_bkn\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bkn\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bkn\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bkn\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_bkn\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_bkn\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bkn\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bkn\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bkn\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bkn\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bkn\_ .icon-shape,#chatgpt-mermaid-\_r_bkn\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bkn\_ .icon-shape p,#chatgpt-mermaid-\_r_bkn\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_bkn\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bkn\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bkn\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bkn\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bkn\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_bkn\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bkn\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bkn\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bkn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bkn\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bkn\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bkn\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bkn\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bkn\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_bkn\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bkn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bkn\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bkn\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bkn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bkn\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bkn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bkn\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bkn\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bkn\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bkn\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bkn\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_bkn\_ .node rect,#chatgpt-mermaid-\_r_bkn\_ .node circle,#chatgpt-mermaid-\_r_bkn\_ .node ellipse,#chatgpt-mermaid-\_r_bkn\_ .node polygon,#chatgpt-mermaid-\_r_bkn\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bkn\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bkn\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bkn\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bkn\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bkn\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Receive messageBegin database transactionIdentity already processed?Return prior outcomeReject and investigateExecute business effectInsert inbox receiptCommitAcknowledge brokerYes, identicalYes, conflictingNo

The receipt and business effect must share the appropriate atomic boundary.

### **4.6 SQL Server transactional inbox example**

```sql
CREATE TABLE dbo.MessageInbox
(
    ConsumerName NVARCHAR(100) NOT NULL,
    MessageId NVARCHAR(200) NOT NULL,
    PayloadHash BINARY(32) NOT NULL,
    ProcessedAt DATETIME2 NOT NULL
        DEFAULT SYSUTCDATETIME(),

    CONSTRAINT PK_MessageInbox
        PRIMARY KEY (ConsumerName, MessageId)
);
```

Representative processing transaction:

```sql
SET XACT_ABORT ON;

BEGIN TRY
    BEGIN TRANSACTION;

    DECLARE @ExistingHash BINARY(32);

    SELECT @ExistingHash = PayloadHash
    FROM dbo.MessageInbox WITH (UPDLOCK, HOLDLOCK)
    WHERE ConsumerName = @ConsumerName
      AND MessageId = @MessageId;

    IF @ExistingHash IS NOT NULL
    BEGIN
        IF @ExistingHash <> @PayloadHash
            THROW 50001, 'Conflicting message identity', 1;

        COMMIT;
        RETURN;
    END;

    -- Execute authoritative business mutation here.
    -- Validate financial invariants and stable payment identity.

    INSERT INTO dbo.MessageInbox
    (
        ConsumerName,
        MessageId,
        PayloadHash
    )
    VALUES
    (
        @ConsumerName,
        @MessageId,
        @PayloadHash
    );

    COMMIT;
END TRY
BEGIN CATCH
    IF @@TRANCOUNT > 0
        ROLLBACK;

    THROW;
END CATCH;
```

The message broker is acknowledged only after this transaction succeeds.

The financial mutation itself must enforce domain-specific invariants, including balance constraints, ledger balancing and business idempotency.

### **4.7 Message deduplication versus business deduplication**

Consider:

```plaintext
Message ID M1 → Payment P100
Message ID M2 → Payment P100
```

A message inbox alone treats M1 and M2 as different messages.

A payment service also needs a unique business operation identity, such as `PaymentId` combined with the operation type.

Otherwise, two different messages can produce the same unintended financial effect.

### **4.8 Transactional outbox**

\#chatgpt-mermaid-\_r_bl6\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bl6\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bl6\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bl6\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_bl6\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bl6\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bl6\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bl6\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bl6\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bl6\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bl6\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bl6\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bl6\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bl6\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bl6\_ p{margin:0;}#chatgpt-mermaid-\_r_bl6\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bl6\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bl6\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bl6\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bl6\_ .label text,#chatgpt-mermaid-\_r_bl6\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bl6\_ .node rect,#chatgpt-mermaid-\_r_bl6\_ .node circle,#chatgpt-mermaid-\_r_bl6\_ .node ellipse,#chatgpt-mermaid-\_r_bl6\_ .node polygon,#chatgpt-mermaid-\_r_bl6\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_bl6\_ .rough-node .label text,#chatgpt-mermaid-\_r_bl6\_ .node .label text,#chatgpt-mermaid-\_r_bl6\_ .image-shape .label,#chatgpt-mermaid-\_r_bl6\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bl6\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bl6\_ .rough-node .label,#chatgpt-mermaid-\_r_bl6\_ .node .label,#chatgpt-mermaid-\_r_bl6\_ .image-shape .label,#chatgpt-mermaid-\_r_bl6\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bl6\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bl6\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bl6\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bl6\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_bl6\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_bl6\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bl6\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bl6\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bl6\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_bl6\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_bl6\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bl6\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bl6\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bl6\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bl6\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bl6\_ .icon-shape,#chatgpt-mermaid-\_r_bl6\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bl6\_ .icon-shape p,#chatgpt-mermaid-\_r_bl6\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_bl6\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bl6\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bl6\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bl6\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bl6\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_bl6\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bl6\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bl6\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bl6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bl6\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bl6\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bl6\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bl6\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bl6\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_bl6\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bl6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bl6\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bl6\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bl6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bl6\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bl6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bl6\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bl6\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bl6\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bl6\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bl6\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_bl6\_ .node rect,#chatgpt-mermaid-\_r_bl6\_ .node circle,#chatgpt-mermaid-\_r_bl6\_ .node ellipse,#chatgpt-mermaid-\_r_bl6\_ .node polygon,#chatgpt-mermaid-\_r_bl6\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bl6\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bl6\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bl6\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bl6\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bl6\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Application transactionUpdate business stateInsert outbox eventSingle database commitOutbox relay or CDCBrokerIdempotent consumer

The outbox solves the local atomicity problem between business state and publication intent.

It does not eliminate duplicate broker publication. A relay can publish successfully and fail before recording its publication progress.

Stable event identities make replay safe within the applicable deduplication contract.

### **4.9 Outbox schema**

```sql
CREATE TABLE dbo.Outbox
(
    EventId UNIQUEIDENTIFIER NOT NULL PRIMARY KEY,
    AggregateId NVARCHAR(200) NOT NULL,
    AggregateVersion BIGINT NOT NULL,
    EventType NVARCHAR(100) NOT NULL,
    Payload NVARCHAR(MAX) NOT NULL,
    CreatedAt DATETIME2 NOT NULL
        DEFAULT SYSUTCDATETIME(),
    PublishedAt DATETIME2 NULL
);
```

A payment transaction can insert an outbox event atomically with its authoritative ledger mutation.

An outbox relay subsequently publishes the event and updates publication metadata.

### **4.10 Ordering guarantees**

| Ordering scope            | Typical feasibility                        |
| ------------------------- | ------------------------------------------ |
| Single producer sequence  | Supported under defined producer contracts |
| Single partition          | Natural append order                       |
| Single business aggregate | Route consistently by aggregate identity   |
| Across partitions         | Requires additional coordination           |
| Global business causality | Requires explicit dependency semantics     |
| Event-time order          | Requires buffering and late-event policies |

Routing account A's events to one partition can preserve their append order.

A transfer affecting accounts A and B may span two independent ordering domains. Publishing two messages does not automatically make their consumption atomic.

### **4.11 Consumer fencing**

When a consumer loses ownership of a partition, it must not continue committing progress as though it remains the owner.

\\[ AcceptAck \iff Epoch\_{consumer}=Epoch\_{current} \\]

A broker can fence acknowledgement operations using ownership generations.

However, fencing a broker checkpoint does not prevent an obsolete consumer from writing to an unrelated database.

External business effects need their own concurrency and idempotency controls.

### **4.12 Poison messages**

A poison message repeatedly fails processing because of malformed data, incompatible schema, missing dependencies or a permanent business error.

\#chatgpt-mermaid-\_r_blo\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_blo\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_blo\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_blo\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_blo\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_blo\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_blo\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_blo\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_blo\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_blo\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_blo\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_blo\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_blo\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_blo\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_blo\_ p{margin:0;}#chatgpt-mermaid-\_r_blo\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_blo\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_blo\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_blo\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_blo\_ .label text,#chatgpt-mermaid-\_r_blo\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_blo\_ .node rect,#chatgpt-mermaid-\_r_blo\_ .node circle,#chatgpt-mermaid-\_r_blo\_ .node ellipse,#chatgpt-mermaid-\_r_blo\_ .node polygon,#chatgpt-mermaid-\_r_blo\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_blo\_ .rough-node .label text,#chatgpt-mermaid-\_r_blo\_ .node .label text,#chatgpt-mermaid-\_r_blo\_ .image-shape .label,#chatgpt-mermaid-\_r_blo\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_blo\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_blo\_ .rough-node .label,#chatgpt-mermaid-\_r_blo\_ .node .label,#chatgpt-mermaid-\_r_blo\_ .image-shape .label,#chatgpt-mermaid-\_r_blo\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_blo\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_blo\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_blo\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_blo\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_blo\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_blo\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_blo\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_blo\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_blo\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_blo\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_blo\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_blo\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_blo\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_blo\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_blo\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_blo\_ .icon-shape,#chatgpt-mermaid-\_r_blo\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_blo\_ .icon-shape p,#chatgpt-mermaid-\_r_blo\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_blo\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_blo\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_blo\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_blo\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_blo\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_blo\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_blo\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_blo\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_blo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_blo\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_blo\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_blo\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_blo\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_blo\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_blo\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_blo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_blo\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_blo\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_blo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_blo\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_blo\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_blo\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_blo\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_blo\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_blo\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_blo\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_blo\_ .node rect,#chatgpt-mermaid-\_r_blo\_ .node circle,#chatgpt-mermaid-\_r_blo\_ .node ellipse,#chatgpt-mermaid-\_r_blo\_ .node polygon,#chatgpt-mermaid-\_r_blo\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_blo\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_blo\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_blo\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_blo\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_blo\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Deliver messageProcessing outcomeAcknowledgeRetry with backoffQuarantineRetry limit reached?Dead-letter investigationControlled replay orcompensationSuccessTransient failurePermanent failureYes

Dead-lettering is not equivalent to resolving a business obligation.

For an ordered CDC stream, skipping one transaction may make every subsequent transaction invalid. Such streams generally require repair or reconstruction rather than arbitrary skipping.

## **5. Apache Kafka internals**

### **5.1 Kafka architecture**

Apache Kafka is a distributed event-streaming platform built around partitioned retained logs.

\#chatgpt-mermaid-\_r_blq\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_blq\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_blq\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_blq\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_blq\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_blq\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_blq\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_blq\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_blq\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_blq\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_blq\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_blq\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_blq\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_blq\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_blq\_ p{margin:0;}#chatgpt-mermaid-\_r_blq\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_blq\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_blq\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_blq\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_blq\_ .label text,#chatgpt-mermaid-\_r_blq\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_blq\_ .node rect,#chatgpt-mermaid-\_r_blq\_ .node circle,#chatgpt-mermaid-\_r_blq\_ .node ellipse,#chatgpt-mermaid-\_r_blq\_ .node polygon,#chatgpt-mermaid-\_r_blq\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_blq\_ .rough-node .label text,#chatgpt-mermaid-\_r_blq\_ .node .label text,#chatgpt-mermaid-\_r_blq\_ .image-shape .label,#chatgpt-mermaid-\_r_blq\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_blq\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_blq\_ .rough-node .label,#chatgpt-mermaid-\_r_blq\_ .node .label,#chatgpt-mermaid-\_r_blq\_ .image-shape .label,#chatgpt-mermaid-\_r_blq\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_blq\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_blq\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_blq\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_blq\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_blq\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_blq\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_blq\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_blq\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_blq\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_blq\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_blq\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_blq\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_blq\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_blq\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_blq\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_blq\_ .icon-shape,#chatgpt-mermaid-\_r_blq\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_blq\_ .icon-shape p,#chatgpt-mermaid-\_r_blq\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_blq\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_blq\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_blq\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_blq\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_blq\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_blq\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_blq\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_blq\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_blq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_blq\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_blq\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_blq\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_blq\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_blq\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_blq\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_blq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_blq\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_blq\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_blq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_blq\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_blq\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_blq\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_blq\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_blq\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_blq\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_blq\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_blq\_ .node rect,#chatgpt-mermaid-\_r_blq\_ .node circle,#chatgpt-mermaid-\_r_blq\_ .node ellipse,#chatgpt-mermaid-\_r_blq\_ .node polygon,#chatgpt-mermaid-\_r_blq\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_blq\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_blq\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_blq\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_blq\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_blq\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ProducerPartition leaderLocal append logFollower replica 1Follower replica 2Consumer fetchKRaft controller quorumGroup coordination

Kafka's metadata consensus and topic-partition replication are distinct mechanisms.

KRaft manages cluster metadata through a Raft-based controller quorum. Topic partitions use Kafka's own leader and follower replication protocol.

### **5.2 Producer internals**

Conceptual producer pipeline:

```plaintext
Application record
    → Serializer
    → Partitioner
    → Record accumulator
    → Per-partition batch
    → Compression
    → Sender network thread
    → Partition leader
    → Acknowledgement or retry
```

Important producer settings include:

| Setting                                 | Responsibility                           |
| --------------------------------------- | ---------------------------------------- |
| `acks`                                  | Required broker acknowledgement behavior |
| `batch.size`                            | Target batch capacity                    |
| `linger.ms`                             | Additional batching wait                 |
| `compression.type`                      | Compression algorithm                    |
| `enable.idempotence`                    | Producer retry deduplication             |
| `delivery.timeout.ms`                   | Delivery deadline                        |
| `max.in.flight.requests.per.connection` | Outstanding requests                     |
| `buffer.memory`                         | Producer buffering budget                |

Defaults and valid combinations depend on the selected Kafka release.

### **5.3 Broker append path**

```plaintext
Network receive
    → Request parsing
    → Authorization
    → Leader validation
    → Producer sequence validation
    → Record batch validation
    → Append to local log
    → Follower replication
    → Evaluate acknowledgement condition
    → Return response
```

Kafka benefits from append-oriented I/O, batching, operating-system page cache and efficient transfer mechanisms.

### **5.4 Page cache and zero-copy concepts**

Kafka commonly relies heavily on the operating-system page cache.

A conventional transfer can involve copying data between kernel buffers, application memory and network buffers.

Zero-copy techniques such as `sendfile` can reduce unnecessary user-space copies under suitable conditions.

Encryption, compression handling, protocol transformations and runtime implementation details may change the actual transfer path.

### **5.5 Replication factor and ISR**

ISR means in-sync replicas.

A representative partition:

| Replica  | Log end offset | State               |
| -------- | -------------- | ------------------- |
| Broker A | 120            | Leader              |
| Broker B | 120            | In sync             |
| Broker C | 112            | Potentially lagging |

ISR membership depends on Kafka's configured synchronization criteria, not simply whether every replica has exactly the same instantaneous offset.

### **5.6&#x20;**`acks=all`**&#x20;and minimum ISR**

Representative topic configuration:

```properties
replication.factor=3
min.insync.replicas=2
```

Producer:

```properties
acks=all
enable.idempotence=true
```

With `acks=all`, the leader waits for the required in-sync replication condition. `min.insync.replicas` determines whether the available ISR is sufficient for such writes.

This is not identical to Raft majority commitment, and an acknowledgement does not necessarily mean every replica has individually performed synchronous disk persistence.

### **5.7 High watermark and last stable offset**

Illustrative exclusive offset boundaries. Read-committed consumers also filter aborted transactional records within the eligible range.

- **LEO:** Log end offset, representing the next append position.
- **HW:** High watermark, defining the applicable replicated visibility boundary.
- **LSO:** Last stable offset, constrained by unresolved transactions and the high watermark.

### **5.8 Idempotent producers**

Kafka uses producer identities, epochs and sequence numbers to recognize retries within the producer protocol.

Conceptually:

```plaintext
Producer ID: 42
Producer epoch: 3
Partition: 7
Sequence: 100
```

A repeated sequence can be recognized as a retry rather than a new append.

This does not automatically deduplicate an arbitrary business event republished by an unrelated producer identity.

### **5.9 Kafka transactions**

Kafka transactions can atomically publish records to multiple partitions and include consumed-offset progress within the supported transactional workflow.

\#chatgpt-mermaid-\_r_bms\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bms\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bms\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bms\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_bms\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bms\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bms\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bms\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bms\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bms\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bms\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bms\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bms\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bms\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bms\_ p{margin:0;}#chatgpt-mermaid-\_r_bms\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bms\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bms\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bms\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bms\_ .label text,#chatgpt-mermaid-\_r_bms\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bms\_ .node rect,#chatgpt-mermaid-\_r_bms\_ .node circle,#chatgpt-mermaid-\_r_bms\_ .node ellipse,#chatgpt-mermaid-\_r_bms\_ .node polygon,#chatgpt-mermaid-\_r_bms\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_bms\_ .rough-node .label text,#chatgpt-mermaid-\_r_bms\_ .node .label text,#chatgpt-mermaid-\_r_bms\_ .image-shape .label,#chatgpt-mermaid-\_r_bms\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bms\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bms\_ .rough-node .label,#chatgpt-mermaid-\_r_bms\_ .node .label,#chatgpt-mermaid-\_r_bms\_ .image-shape .label,#chatgpt-mermaid-\_r_bms\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bms\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bms\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bms\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bms\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_bms\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_bms\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bms\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bms\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bms\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_bms\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_bms\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bms\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bms\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bms\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bms\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bms\_ .icon-shape,#chatgpt-mermaid-\_r_bms\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bms\_ .icon-shape p,#chatgpt-mermaid-\_r_bms\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_bms\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bms\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bms\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bms\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bms\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_bms\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bms\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bms\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bms\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bms\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bms\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bms\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bms\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bms\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_bms\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bms\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bms\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bms\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bms\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bms\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bms\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bms\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bms\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bms\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bms\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bms\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_bms\_ .node rect,#chatgpt-mermaid-\_r_bms\_ .node circle,#chatgpt-mermaid-\_r_bms\_ .node ellipse,#chatgpt-mermaid-\_r_bms\_ .node polygon,#chatgpt-mermaid-\_r_bms\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bms\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bms\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bms\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bms\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bms\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Input topicTransactionalconsumer-producerOutput topic AOutput topic BConsumed offsetsKafka transaction commit

This enables important consume-transform-produce exactly-once processing patterns inside Kafka's transaction boundary.

An external SQL Server payment posting is not automatically included in that transaction.

### **5.10 Consumer group internals**

Consumer-group coordination manages membership, partition assignment and committed offsets.

Important concepts include heartbeats, session expiration, assignment strategies, group generations, cooperative rebalancing and static membership.

The precise coordination protocol depends on the Kafka version and configured group protocol.

### **5.11 Eager versus cooperative rebalancing**

| Rebalance strategy | Operational behavior                     |
| ------------------ | ---------------------------------------- |
| Eager              | Broad revocation before reassignment     |
| Cooperative        | Incremental revocation and reassignment  |
| Static membership  | Can reduce unnecessary membership churn  |
| Manual assignment  | Application controls partition ownership |

A consumer must handle partition revocation safely, including unfinished work and checkpoint ownership.

### **5.12 Consumer concurrency**

Within a conventional consumer group, a partition is assigned to at most one active consumer at a time under the group's ownership protocol.

For eight partitions and twelve consumers, four consumers may remain idle.

Parallelizing processing inside a partition requires careful completion tracking to avoid committing past unfinished offsets.

### **5.13 Kafka administration laboratory**

Representative commands for an existing Kafka environment:

```bash
kafka-topics.sh \
  --bootstrap-server localhost:9092 \
  --create \
  --topic banking.payments \
  --partitions 12 \
  --replication-factor 3
```

```bash
kafka-topics.sh \
  --bootstrap-server localhost:9092 \
  --describe \
  --topic banking.payments
```

```bash
kafka-consumer-groups.sh \
  --bootstrap-server localhost:9092 \
  --describe \
  --group payment-workers
```

A replication factor of three requires sufficient available brokers.

These commands are instructional; no live Kafka cluster was deployed for this lesson.

## **6. RabbitMQ and alternative messaging architectures**

### **6.1 RabbitMQ architecture**

RabbitMQ uses exchanges, bindings and queues to route messages.

\#chatgpt-mermaid-\_r_bnj\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bnj\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bnj\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bnj\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_bnj\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bnj\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bnj\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bnj\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bnj\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bnj\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bnj\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bnj\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bnj\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bnj\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bnj\_ p{margin:0;}#chatgpt-mermaid-\_r_bnj\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bnj\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bnj\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bnj\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bnj\_ .label text,#chatgpt-mermaid-\_r_bnj\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bnj\_ .node rect,#chatgpt-mermaid-\_r_bnj\_ .node circle,#chatgpt-mermaid-\_r_bnj\_ .node ellipse,#chatgpt-mermaid-\_r_bnj\_ .node polygon,#chatgpt-mermaid-\_r_bnj\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_bnj\_ .rough-node .label text,#chatgpt-mermaid-\_r_bnj\_ .node .label text,#chatgpt-mermaid-\_r_bnj\_ .image-shape .label,#chatgpt-mermaid-\_r_bnj\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bnj\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bnj\_ .rough-node .label,#chatgpt-mermaid-\_r_bnj\_ .node .label,#chatgpt-mermaid-\_r_bnj\_ .image-shape .label,#chatgpt-mermaid-\_r_bnj\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bnj\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bnj\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bnj\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bnj\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_bnj\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_bnj\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bnj\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bnj\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bnj\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_bnj\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_bnj\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bnj\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bnj\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bnj\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bnj\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bnj\_ .icon-shape,#chatgpt-mermaid-\_r_bnj\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bnj\_ .icon-shape p,#chatgpt-mermaid-\_r_bnj\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_bnj\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bnj\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bnj\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bnj\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bnj\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_bnj\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bnj\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bnj\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bnj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bnj\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bnj\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bnj\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bnj\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bnj\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_bnj\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bnj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bnj\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bnj\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bnj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bnj\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bnj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bnj\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bnj\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bnj\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bnj\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bnj\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_bnj\_ .node rect,#chatgpt-mermaid-\_r_bnj\_ .node circle,#chatgpt-mermaid-\_r_bnj\_ .node ellipse,#chatgpt-mermaid-\_r_bnj\_ .node polygon,#chatgpt-mermaid-\_r_bnj\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bnj\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bnj\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bnj\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bnj\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bnj\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}PublisherExchangePayment queueNotification queueFraud queuePayment workersNotification workersFraud workersBinding ABinding BBinding C

### **6.2 Exchange types**

| Exchange | Routing behavior                |
| -------- | ------------------------------- |
| Direct   | Exact routing-key match         |
| Topic    | Pattern-based routing           |
| Fanout   | Route to all bound destinations |
| Headers  | Match message headers           |

Example routing keys:

```plaintext
payment.authorized
payment.rejected
payment.settled
customer.updated
account.closed
```

A topic binding such as `payment.*` can receive relevant payment events.

### **6.3 Publisher confirms versus consumer acknowledgements**

Publisher confirms communicate the broker's applicable publication acceptance outcome.

Consumer acknowledgements communicate delivery processing completion.

They operate on different sides of the broker.

Neither acknowledgement independently proves that an external financial workflow completed correctly.

### **6.4 Quorum queues**

RabbitMQ quorum queues use replicated queue state based on Raft.

They are intended for durable, replicated messaging workloads.

Their replication architecture differs from classic queues and RabbitMQ Streams. Queue type, durability settings, publisher confirms and failure assumptions must be considered together.

### **6.5 Prefetch**

Prefetch limits the number of unacknowledged deliveries allowed within the applicable consumer or channel scope.

If a worker has prefetch 100 and average payload size 20 KiB:

\\[ 100\times20KiB\approx1.95MiB \\]

This is payload memory only.

High prefetch can improve throughput but may cause unfair distribution, memory pressure and a large redelivery burst after worker failure.

### **6.6 RabbitMQ administration examples**

```bash
rabbitmqctl list_queues \
  name messages_ready messages_unacknowledged consumers
```

```bash
rabbitmqctl list_connections
rabbitmqctl list_channels
rabbitmq-diagnostics status
```

These commands require a configured RabbitMQ deployment and appropriate privileges.

### **6.7 Apache Pulsar**

Pulsar separates serving brokers from persistent storage through Apache BookKeeper.

\#chatgpt-mermaid-\_r_bo2\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bo2\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bo2\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bo2\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_bo2\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bo2\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bo2\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bo2\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bo2\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bo2\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bo2\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bo2\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bo2\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bo2\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bo2\_ p{margin:0;}#chatgpt-mermaid-\_r_bo2\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bo2\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bo2\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bo2\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bo2\_ .label text,#chatgpt-mermaid-\_r_bo2\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bo2\_ .node rect,#chatgpt-mermaid-\_r_bo2\_ .node circle,#chatgpt-mermaid-\_r_bo2\_ .node ellipse,#chatgpt-mermaid-\_r_bo2\_ .node polygon,#chatgpt-mermaid-\_r_bo2\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_bo2\_ .rough-node .label text,#chatgpt-mermaid-\_r_bo2\_ .node .label text,#chatgpt-mermaid-\_r_bo2\_ .image-shape .label,#chatgpt-mermaid-\_r_bo2\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bo2\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bo2\_ .rough-node .label,#chatgpt-mermaid-\_r_bo2\_ .node .label,#chatgpt-mermaid-\_r_bo2\_ .image-shape .label,#chatgpt-mermaid-\_r_bo2\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bo2\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bo2\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bo2\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bo2\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_bo2\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_bo2\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bo2\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bo2\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bo2\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_bo2\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_bo2\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bo2\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bo2\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bo2\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bo2\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bo2\_ .icon-shape,#chatgpt-mermaid-\_r_bo2\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bo2\_ .icon-shape p,#chatgpt-mermaid-\_r_bo2\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_bo2\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bo2\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bo2\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bo2\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bo2\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_bo2\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bo2\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bo2\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bo2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bo2\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bo2\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bo2\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bo2\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bo2\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_bo2\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bo2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bo2\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bo2\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bo2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bo2\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bo2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bo2\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bo2\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bo2\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bo2\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bo2\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_bo2\_ .node rect,#chatgpt-mermaid-\_r_bo2\_ .node circle,#chatgpt-mermaid-\_r_bo2\_ .node ellipse,#chatgpt-mermaid-\_r_bo2\_ .node polygon,#chatgpt-mermaid-\_r_bo2\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bo2\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bo2\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bo2\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bo2\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bo2\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ProducerPulsar brokerManaged ledgerBookKeeper bookie ABookKeeper bookie BBookKeeper bookie CSubscriptionsConsumers

This disaggregation can allow serving capacity and storage capacity to scale independently.

Subscription types provide different consumption and ordering behavior, including exclusive, failover, shared and key-shared patterns.

### **6.8 NATS JetStream**

JetStream adds persistent streams and consumer state to the NATS ecosystem.

It supports acknowledgement policies, replay, retention and replicated streams.

Core NATS messaging and JetStream persistence should not be treated as having identical delivery guarantees.

### **6.9 Redis Streams**

Redis Streams provide append-oriented entries and consumer-group mechanisms.

```redis
XADD payments * paymentId PAY-1001 status AUTHORIZED
```

```redis
XGROUP CREATE payments workers 0 MKSTREAM
```

```redis
XREADGROUP GROUP workers worker-1 COUNT 10 STREAMS payments >
```

```redis
XPENDING payments workers
```

```redis
XACK payments workers 1760000000000-0
```

The pending entries list tracks delivered but unacknowledged messages.

Durability depends on Redis persistence, replication, failover and stream-retention configuration.

### **6.10 Technology comparison**

| Technology           | Primary architecture                  | Strong use case                |
| -------------------- | ------------------------------------- | ------------------------------ |
| Kafka                | Partitioned retained log              | CDC, replay, event streaming   |
| RabbitMQ             | Exchange and queue routing            | Work queues, command messaging |
| Pulsar               | Disaggregated persistent messaging    | Large multitenant streaming    |
| NATS JetStream       | Subject-based persistent messaging    | Service messaging              |
| Redis Streams        | In-memory-oriented persistent streams | Lightweight event pipelines    |
| Azure Service Bus    | Managed queues and topics             | Enterprise workflows           |
| Azure Event Hubs     | Managed partitioned event ingestion   | Telemetry and CDC              |
| AWS SQS              | Managed queues                        | Decoupled task processing      |
| AWS SNS              | Managed publish-subscribe             | Event fan-out                  |
| Google Cloud Pub/Sub | Managed topic subscriptions           | Cloud event distribution       |

The choice should follow required semantics, operational constraints and workload characteristics rather than popularity.

## **7. Azure and cloud messaging architecture**

### **7.1 Azure Service Bus**

Azure Service Bus supports enterprise messaging through queues, topics and subscriptions.

Important capabilities include:

| Capability          | Engineering purpose                                       |
| ------------------- | --------------------------------------------------------- |
| Peek-lock           | Receive without immediately removing the message          |
| Complete            | Acknowledge successful processing                         |
| Abandon             | Release message for redelivery                            |
| Dead-letter         | Quarantine unsuccessful messages                          |
| Lock renewal        | Extend processing ownership                               |
| Sessions            | Coordinate related ordered messages                       |
| Duplicate detection | Recognize repeated message IDs within a configured window |
| Scheduled messages  | Deliver work after a specified time                       |
| Transactions        | Coordinate supported broker operations                    |

Feature availability and limits depend on the service tier and configuration.

### **7.2 Peek-lock failure scenario**

DatabaseWorker BWorker AService BusDatabaseWorker BWorker AService Bus#chatgpt-mermaid-\_r_bp3\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bp3\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bp3\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bp3\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_bp3\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bp3\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bp3\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bp3\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bp3\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bp3\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bp3\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bp3\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bp3\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bp3\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bp3\_ p{margin:0;}#chatgpt-mermaid-\_r_bp3\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_bp3\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bp3\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bp3\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_bp3\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bp3\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_bp3\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_bp3\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_bp3\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_bp3\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bp3\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_bp3\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_bp3\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_bp3\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_bp3\_ .labelText,#chatgpt-mermaid-\_r_bp3\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_bp3\_ .loopText,#chatgpt-mermaid-\_r_bp3\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_bp3\_ .sectionTitle,#chatgpt-mermaid-\_r_bp3\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_bp3\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_bp3\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_bp3\_ .noteText,#chatgpt-mermaid-\_r_bp3\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_bp3\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_bp3\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_bp3\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_bp3\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_bp3\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_bp3\_ .actor-man circle,#chatgpt-mermaid-\_r_bp3\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_bp3\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_bp3\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_bp3\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bp3\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bp3\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bp3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bp3\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bp3\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bp3\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bp3\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bp3\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_bp3\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bp3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bp3\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bp3\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bp3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bp3\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bp3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bp3\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Processing exceeds lock durationStable business identity prevents duplicate effectMessage with lockBegin processingRedeliver messageAttempt same operation

A message lock is not a distributed database transaction.

Automatic lock renewal reduces accidental expiration but cannot eliminate all duplicate-delivery scenarios.

### **7.3 Azure Event Hubs**

Event Hubs is oriented toward high-throughput partitioned event ingestion.

Its architecture includes producers, partitions, retained events, consumer groups and checkpoint stores.

\#chatgpt-mermaid-\_r_bp4\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bp4\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bp4\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bp4\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_bp4\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bp4\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bp4\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bp4\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bp4\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bp4\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bp4\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bp4\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bp4\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bp4\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bp4\_ p{margin:0;}#chatgpt-mermaid-\_r_bp4\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bp4\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bp4\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bp4\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bp4\_ .label text,#chatgpt-mermaid-\_r_bp4\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bp4\_ .node rect,#chatgpt-mermaid-\_r_bp4\_ .node circle,#chatgpt-mermaid-\_r_bp4\_ .node ellipse,#chatgpt-mermaid-\_r_bp4\_ .node polygon,#chatgpt-mermaid-\_r_bp4\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_bp4\_ .rough-node .label text,#chatgpt-mermaid-\_r_bp4\_ .node .label text,#chatgpt-mermaid-\_r_bp4\_ .image-shape .label,#chatgpt-mermaid-\_r_bp4\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bp4\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bp4\_ .rough-node .label,#chatgpt-mermaid-\_r_bp4\_ .node .label,#chatgpt-mermaid-\_r_bp4\_ .image-shape .label,#chatgpt-mermaid-\_r_bp4\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bp4\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bp4\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bp4\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bp4\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_bp4\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_bp4\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bp4\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bp4\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bp4\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_bp4\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_bp4\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bp4\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bp4\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bp4\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bp4\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bp4\_ .icon-shape,#chatgpt-mermaid-\_r_bp4\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bp4\_ .icon-shape p,#chatgpt-mermaid-\_r_bp4\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_bp4\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bp4\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bp4\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bp4\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bp4\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_bp4\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bp4\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bp4\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bp4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bp4\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bp4\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bp4\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bp4\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bp4\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_bp4\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bp4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bp4\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bp4\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bp4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bp4\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bp4\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bp4\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bp4\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bp4\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bp4\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bp4\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_bp4\_ .node rect,#chatgpt-mermaid-\_r_bp4\_ .node circle,#chatgpt-mermaid-\_r_bp4\_ .node ellipse,#chatgpt-mermaid-\_r_bp4\_ .node polygon,#chatgpt-mermaid-\_r_bp4\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bp4\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bp4\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bp4\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bp4\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bp4\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}SQL CDC / application eventsEvent HubsPartition 0Partition 1Partition 2Fraud consumer groupAnalytics consumer groupCheckpoint storeDatabricks / analyticalplatform

Event Hubs is generally a more natural fit for large event streams than individually acknowledged business work queues.

### **7.4 Service Bus versus Event Hubs**

| Requirement                   | Service Bus                | Event Hubs                   |
| ----------------------------- | -------------------------- | ---------------------------- |
| Payment command queue         | Strong fit                 | Less natural                 |
| Individual message settlement | Supported                  | Offset-oriented              |
| Dead-letter queue             | Native mechanism           | Application-defined handling |
| High-volume CDC               | Possible                   | Strong fit                   |
| Independent stream replay     | Limited by queue semantics | Natural                      |
| Ordered business sessions     | Supported                  | Partition ordering           |
| Long analytical pipelines     | Less natural               | Strong fit                   |

### **7.5 AWS and Google Cloud equivalents**

| Azure                | AWS                        | Google Cloud            |
| -------------------- | -------------------------- | ----------------------- |
| Service Bus queue    | SQS                        | Pub/Sub subscription    |
| Service Bus topic    | SNS with subscribers       | Pub/Sub topic           |
| Event Hubs           | Kinesis Data Streams / MSK | Pub/Sub / managed Kafka |
| Event-driven compute | Lambda                     | Cloud Run / Functions   |

These are architectural analogies, not exact semantic equivalences.

For example, SQS Standard and FIFO queues have different ordering and deduplication contracts. Google Cloud Pub/Sub exactly-once delivery has documented scope and subscription requirements.

### **7.6 Enterprise banking cloud reference architecture**

\#chatgpt-mermaid-\_r_bpb\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bpb\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bpb\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bpb\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_bpb\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bpb\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bpb\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bpb\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bpb\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bpb\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bpb\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bpb\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bpb\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bpb\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bpb\_ p{margin:0;}#chatgpt-mermaid-\_r_bpb\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bpb\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bpb\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bpb\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bpb\_ .label text,#chatgpt-mermaid-\_r_bpb\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bpb\_ .node rect,#chatgpt-mermaid-\_r_bpb\_ .node circle,#chatgpt-mermaid-\_r_bpb\_ .node ellipse,#chatgpt-mermaid-\_r_bpb\_ .node polygon,#chatgpt-mermaid-\_r_bpb\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_bpb\_ .rough-node .label text,#chatgpt-mermaid-\_r_bpb\_ .node .label text,#chatgpt-mermaid-\_r_bpb\_ .image-shape .label,#chatgpt-mermaid-\_r_bpb\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bpb\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bpb\_ .rough-node .label,#chatgpt-mermaid-\_r_bpb\_ .node .label,#chatgpt-mermaid-\_r_bpb\_ .image-shape .label,#chatgpt-mermaid-\_r_bpb\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bpb\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bpb\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bpb\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bpb\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_bpb\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_bpb\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bpb\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bpb\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bpb\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_bpb\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_bpb\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bpb\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bpb\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bpb\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bpb\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bpb\_ .icon-shape,#chatgpt-mermaid-\_r_bpb\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bpb\_ .icon-shape p,#chatgpt-mermaid-\_r_bpb\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_bpb\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bpb\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bpb\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bpb\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bpb\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_bpb\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bpb\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bpb\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bpb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bpb\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bpb\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bpb\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bpb\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bpb\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_bpb\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bpb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bpb\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bpb\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bpb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bpb\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bpb\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bpb\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bpb\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bpb\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bpb\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bpb\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_bpb\_ .node rect,#chatgpt-mermaid-\_r_bpb\_ .node circle,#chatgpt-mermaid-\_r_bpb\_ .node ellipse,#chatgpt-mermaid-\_r_bpb\_ .node polygon,#chatgpt-mermaid-\_r_bpb\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bpb\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bpb\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bpb\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bpb\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bpb\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}API ManagementPayment command APIAuthoritative SQL transactionTransactional outboxService BusPayment workflow workersLedger / settlement serviceCDC pipelineEvent HubsFraud analyticsDatabricks LakehouseCache invalidationRegulatory projectionsAzure Monitor /OpenTelemetry

Separate command processing from analytical event streaming where their delivery, retention and operational requirements differ.

## **8. C# and .NET messaging implementation**

### **8.1 Azure Service Bus consumer**

Representative implementation using `Azure.Messaging.ServiceBus`:

```csharp
var processor = client.CreateProcessor(
    "payment-commands",
    new ServiceBusProcessorOptions
    {
        AutoCompleteMessages = false,
        MaxConcurrentCalls = 16,
        PrefetchCount = 32,
        MaxAutoLockRenewalDuration =
            TimeSpan.FromMinutes(5)
    });

processor.ProcessMessageAsync += async args =>
{
    var message = args.Message;

    await paymentService.ApplyIdempotentlyAsync(
        message.MessageId,
        message.Body.ToString(),
        args.CancellationToken);

    await args.CompleteMessageAsync(
        message,
        args.CancellationToken);
};

processor.ProcessErrorAsync += args =>
{
    logger.LogError(
        args.Exception,
        "Messaging failure: {Source}",
        args.ErrorSource);

    return Task.CompletedTask;
};

await processor.StartProcessingAsync();
```

`ApplyIdempotentlyAsync` must commit the authoritative effect and receipt atomically.

If message completion fails after that commit, redelivery must not repeat the financial mutation.

### **8.2 Kafka producer in C#**

Representative Confluent.Kafka configuration:

```csharp
var config = new ProducerConfig
{
    BootstrapServers = "broker1:9092,broker2:9092",
    Acks = Acks.All,
    EnableIdempotence = true,
    CompressionType = CompressionType.Lz4,
    LingerMs = 5
};

using var producer =
    new ProducerBuilder<string, string>(config)
        .Build();

var result = await producer.ProduceAsync(
    "banking.payments",
    new Message<string, string>
    {
        Key = accountId,
        Value = serializedEvent
    });
```

The delivery result is publication evidence, not payment completion evidence.

### **8.3 Kafka consumer in C#**

```csharp
var config = new ConsumerConfig
{
    BootstrapServers = "broker1:9092,broker2:9092",
    GroupId = "payment-projection",
    EnableAutoCommit = false,
    AutoOffsetReset = AutoOffsetReset.Earliest,
    IsolationLevel = IsolationLevel.ReadCommitted
};

using var consumer =
    new ConsumerBuilder<string, string>(config)
        .Build();

consumer.Subscribe("banking.payments");

try
{
    while (!ct.IsCancellationRequested)
    {
        var record = consumer.Consume(ct);

        await projection.ApplyIdempotentlyAsync(
            record.Message.Value,
            ct);

        consumer.Commit(record);
    }
}
finally
{
    consumer.Close();
}
```

This sequential example makes the checkpoint boundary explicit.

Production consumers need rebalance handling, bounded processing latency, schema validation, cancellation, retries and careful offset tracking.

### **8.4 Parallel processing and contiguous offsets**

Suppose five records are processed concurrently.

| Offset | Processing state |
| ------ | ---------------- |
| 100    | Completed        |
| 101    | Completed        |
| 102    | In progress      |
| 103    | Completed        |
| 104    | Completed        |

The safe next-offset checkpoint is 102, not 105.

A consumer must track the contiguous completed prefix.

### **8.5 Bounded .NET channels**

```csharp
var channel = Channel.CreateBounded<PaymentCommand>(
    new BoundedChannelOptions(1000)
    {
        FullMode = BoundedChannelFullMode.Wait,
        SingleWriter = false,
        SingleReader = false
    });
```

Bounded channels can propagate backpressure between application components.

They are process-local and volatile; they do not replace durable messaging.

### **8.6 MassTransit**

MassTransit provides abstractions for message consumers, transport integration, retries, sagas and outbox patterns.

A representative consumer:

```csharp
public sealed class PaymentConsumer(
    IPaymentService paymentService)
    : IConsumer<AuthorizePayment>
{
    public async Task Consume(
        ConsumeContext<AuthorizePayment> context)
    {
        await paymentService.AuthorizeIdempotentlyAsync(
            context.Message.PaymentId,
            context.Message.AmountMinor,
            context.CancellationToken);
    }
}
```

Middleware retries and outbox facilities are useful, but domain-level financial invariants remain the application's responsibility.

### **8.7 Schema evolution**

A safe message contract must support controlled producer and consumer evolution.

| Change                      | Compatibility consideration         |
| --------------------------- | ----------------------------------- |
| Add optional field          | Often backward-compatible           |
| Remove required field       | Potentially breaking                |
| Rename field                | Usually requires migration strategy |
| Change integer to string    | Potentially breaking                |
| Change currency semantics   | Business-level breaking change      |
| Reuse field for new meaning | Unsafe without explicit versioning  |

Avro, Protocol Buffers and JSON Schema can support compatibility validation, but structural compatibility does not guarantee business-semantic compatibility.

All C# and native messaging examples above are instructional and were not compiled or executed.

## **9. Source-code investigation**

### **9.1 Kafka source architecture**

Representative source areas in the Apache Kafka repository include:

```plaintext
kafka/
├── clients/
│   └── src/main/java/org/apache/kafka/clients/
│       ├── producer/
│       └── consumer/
├── storage/
├── server/
├── core/
├── group-coordinator/
├── transaction-coordinator/
├── metadata/
└── raft/
```

The source tree evolves between releases.

Useful investigation targets include:

| Component               | Investigation focus                     |
| ----------------------- | --------------------------------------- |
| `KafkaProducer`         | Publication lifecycle                   |
| `RecordAccumulator`     | Batch construction and buffering        |
| `Sender`                | Network publication and retries         |
| `ProducerStateManager`  | Producer identity and sequence tracking |
| `UnifiedLog`            | Partition log operations                |
| `LogSegment`            | Segment storage and indexing            |
| `ReplicaManager`        | Partition replication                   |
| Group coordinator       | Consumer membership and progress        |
| Transaction coordinator | Transactional producer state            |
| Raft modules            | KRaft metadata consensus                |

### **9.2 Conceptual Kafka producer call path**

```plaintext
KafkaProducer.send()
    → Serialize record
    → Select partition
    → Append to accumulator
    → Wake sender
    → Construct ProduceRequest
    → Send request
    → Process response
    → Complete delivery future
```

The exact methods and internal branches should be inspected against a pinned release.

### **9.3 RabbitMQ source architecture**

Representative investigation areas include:

```plaintext
rabbitmq-server/
├── deps/rabbit/
├── deps/rabbit_common/
├── deps/rabbitmq_stream/
└── deps/rabbitmq_management/
```

Important modules and related repositories cover queue processes, exchange routing, channels, publisher confirms, quorum queues and the Raft-based `ra` library.

### **9.4 Pulsar source architecture**

```plaintext
pulsar/
├── pulsar-broker/
├── pulsar-client/
├── pulsar-common/
├── managed-ledger/
└── pulsar-metadata/
```

The BookKeeper repository provides additional storage-layer implementation details.

### **9.5 Investigation methodology**

For each selected broker, trace the same operation across its layers:

```plaintext
Client publication
    → Network protocol
    → Broker request handling
    → Routing
    → Persistent append
    → Replication
    → Acknowledgement
    → Consumer delivery
    → Consumer progress
    → Recovery
```

This is analogous to tracing SQL execution through the parser, optimizer, execution engine, buffer pool and transaction log.

**Verification boundary:** These upstream source maps are representative investigation guides. I inspected the actual inherited BankDDS interfaces, but did not download, compile or trace upstream Kafka, RabbitMQ or Pulsar source code in this lesson.

## **10. Build from scratch — BankDDS v0.13**

### **10.1 Actual implementation deliverable**

**BankDDS v0.13 — Persistent Messaging Broker**

Download complete BankDDS v0.13 package

Extended from the actual BankDDS v0.12 archive.

Complete regression suite

# **195 / 195**

Actual regression runtime

# **5.191 s**

Inherited tests passed

# **177**

New messaging tests passed

# **18**

48 inherited files preserved byte-for-byte

Persistent broker and consumer checkpoints

Actual event-store, CDC and cache integration

52-file ZIP archive integrity verified

### **10.2 Baseline verification**

Before introducing the messaging subsystem, I extracted the actual previous package and executed its complete regression suite.

Actual baseline:

```plaintext
----------------------------------------------------------------------
Ran 177 tests in 2.262s

OK
```

The actual CDC and caching implementations were inspected, together with the inherited simulator, Raft, transaction coordinator, event-store and partition-routing interfaces.

No inherited implementation or regression test was modified.

### **10.3 Package structure**

```plaintext
bankdds_v13/
├── simulator.py
├── consistency.py
├── raft.py
├── replication.py
├── transactions.py
├── sharding.py
├── distributed_query.py
├── storage.py
├── indexing.py
├── event_store.py
├── cdc.py
├── caching.py
├── messaging.py             NEW
├── test_messaging.py        NEW
├── README-v13.md            NEW
├── regression-v13.txt       NEW
└── All remaining inherited files
```

### **10.4 Implementation architecture**

\#chatgpt-mermaid-\_r_brp\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_brp\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_brp\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_brp\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_brp\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_brp\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_brp\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_brp\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_brp\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_brp\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_brp\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_brp\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_brp\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_brp\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_brp\_ p{margin:0;}#chatgpt-mermaid-\_r_brp\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_brp\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_brp\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_brp\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_brp\_ .label text,#chatgpt-mermaid-\_r_brp\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_brp\_ .node rect,#chatgpt-mermaid-\_r_brp\_ .node circle,#chatgpt-mermaid-\_r_brp\_ .node ellipse,#chatgpt-mermaid-\_r_brp\_ .node polygon,#chatgpt-mermaid-\_r_brp\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_brp\_ .rough-node .label text,#chatgpt-mermaid-\_r_brp\_ .node .label text,#chatgpt-mermaid-\_r_brp\_ .image-shape .label,#chatgpt-mermaid-\_r_brp\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_brp\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_brp\_ .rough-node .label,#chatgpt-mermaid-\_r_brp\_ .node .label,#chatgpt-mermaid-\_r_brp\_ .image-shape .label,#chatgpt-mermaid-\_r_brp\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_brp\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_brp\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_brp\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_brp\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_brp\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_brp\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_brp\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_brp\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_brp\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_brp\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_brp\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_brp\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_brp\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_brp\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_brp\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_brp\_ .icon-shape,#chatgpt-mermaid-\_r_brp\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_brp\_ .icon-shape p,#chatgpt-mermaid-\_r_brp\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_brp\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_brp\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_brp\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_brp\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_brp\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_brp\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_brp\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_brp\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_brp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_brp\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_brp\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_brp\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_brp\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_brp\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_brp\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_brp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_brp\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_brp\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_brp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_brp\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_brp\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_brp\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_brp\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_brp\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_brp\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_brp\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_brp\_ .node rect,#chatgpt-mermaid-\_r_brp\_ .node circle,#chatgpt-mermaid-\_r_brp\_ .node ellipse,#chatgpt-mermaid-\_r_brp\_ .node polygon,#chatgpt-mermaid-\_r_brp\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_brp\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_brp\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_brp\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_brp\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_brp\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}EventStore v0.10Inherited event adapterCDC Source v0.11Persistent publication pumpSQLite message broker v0.13Logical partition 0Logical partition 1Logical partition 2Consumer-groupcheckpointsCache consumer adapterCDC Target v0.11Cache v0.12Broker acknowledgement

The implementation uses a single persistent SQLite broker database.

Partitions are logical ordering domains, not independent network servers. The inherited Raft and transaction coordinator remain available but are not used to replicate or coordinate the new broker.

### **10.5 Capability matrix**

| Capability                                  | Implementation status |
| ------------------------------------------- | --------------------- |
| Persistent append-only message records      | Implemented           |
| Deterministic partition routing             | Implemented           |
| Per-partition offsets                       | Implemented           |
| Stable message identity                     | Implemented           |
| Durable publication deduplication           | Implemented           |
| Conflicting-payload rejection               | Implemented           |
| Independent consumer groups                 | Implemented           |
| Persistent checkpoints                      | Implemented           |
| Explicit acknowledgement                    | Implemented           |
| Ordered consumption                         | Implemented           |
| Redelivery before acknowledgement           | Implemented           |
| Replay using new consumer groups            | Implemented           |
| Ownership epochs                            | Implemented           |
| Stale acknowledgement rejection             | Implemented           |
| Persistent delivery-attempt counters        | Implemented           |
| Atomic dead-letter reference and checkpoint | Implemented           |
| CDC publication progress                    | Implemented           |
| Cache invalidation integration              | Implemented           |
| Event-store integration                     | Tested                |
| Retry timers and backoff scheduler          | Not implemented       |
| Automatic group rebalancing                 | Not implemented       |
| Network transport                           | Not implemented       |
| Replicated broker storage                   | Not implemented       |
| Log retention and compaction                | Not implemented       |
| Kafka or AMQP protocol compatibility        | Not implemented       |

### **10.6 Persistent broker schema**

The actual implementation creates five SQLite tables.

| Table         | Responsibility                                  |
| ------------- | ----------------------------------------------- |
| `config`      | Fixed partition topology                        |
| `messages`    | Persistent message records                      |
| `groups`      | Consumer progress, ownership epoch and attempts |
| `dead`        | Dead-letter references and reasons              |
| `publication` | Per-source-history CDC publication progress     |

The essential message schema is:

```sql
CREATE TABLE IF NOT EXISTS messages
(
    p INTEGER,
    o INTEGER,
    id TEXT UNIQUE,
    k TEXT,
    body TEXT,
    PRIMARY KEY(p,o)
);
```

Here:

- `p` is the logical partition.
- `o` is the partition-local offset.
- `id` is the globally unique broker message identity.
- `k` is the routing key.
- `body` is the serialized JSON payload.

The model uses trusted application interfaces rather than a fully hardened database schema.

### **10.7 Actual message representation**

```python
@dataclass(frozen=True)
class Message:
    partition: int
    offset: int
    identity: str
    routing: str
    payload: str
```

Messages are immutable Python value objects.

The payload is represented as canonicalized JSON text for identity comparison.

### **10.8 Actual partition routing**

```python
def route(self, k):
    key(k)

    return int.from_bytes(
        hashlib.sha256(k.encode()).digest(),
        'big'
    ) % self.partitions
```

The broker uses deterministic SHA-256 modulo routing.

This is a deliberate simplification rather than reusing the inherited movable-bucket partition map.

A messaging log's ordering domain should not silently change because database shard ownership changes. The implementation therefore persists the partition count and rejects incompatible topology changes.

It does not support online partition expansion or migration.

### **10.9 Actual publication and deduplication**

The core append operation is:

```python
def _append(self, c, identity, routing, payload):
    key(identity)
    p = self.route(routing)

    body = json.dumps(
        payload,
        sort_keys=True,
        separators=(',', ':'),
        allow_nan=False
    )

    old = c.execute(
        '''
        SELECT p,o,id,k,body
        FROM messages
        WHERE id=?
        ''',
        (identity,)
    ).fetchone()

    if old:
        if (old[3], old[4]) != (routing, body):
            raise ValueError('identity conflict')

        return Message(*old)

    o = c.execute(
        '''
        SELECT COALESCE(MAX(o),-1)+1
        FROM messages
        WHERE p=?
        ''',
        (p,)
    ).fetchone()[0]

    c.execute(
        'INSERT INTO messages VALUES(?,?,?,?,?)',
        (p, o, identity, routing, body)
    )

    return Message(p, o, identity, routing, body)
```

The public publication method wraps the operation in the actual inherited SQLite transaction helper.

```python
def publish(self, identity, routing, payload):
    with tx(self.path) as c:
        return self._append(
            c, identity, routing, payload
        )
```

The inherited helper uses `BEGIN IMMEDIATE` and `PRAGMA synchronous=FULL`.

This provides real local transactional persistence, subject to SQLite and underlying filesystem guarantees.

### **10.10 Publication state machine**

\#chatgpt-mermaid-\_r_bsn\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_bsn\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bsn\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_bsn\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_bsn\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bsn\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_bsn\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_bsn\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_bsn\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_bsn\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_bsn\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_bsn\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bsn\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bsn\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_bsn\_ p{margin:0;}#chatgpt-mermaid-\_r_bsn\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bsn\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bsn\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bsn\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_bsn\_ .label text,#chatgpt-mermaid-\_r_bsn\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bsn\_ .node rect,#chatgpt-mermaid-\_r_bsn\_ .node circle,#chatgpt-mermaid-\_r_bsn\_ .node ellipse,#chatgpt-mermaid-\_r_bsn\_ .node polygon,#chatgpt-mermaid-\_r_bsn\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_bsn\_ .rough-node .label text,#chatgpt-mermaid-\_r_bsn\_ .node .label text,#chatgpt-mermaid-\_r_bsn\_ .image-shape .label,#chatgpt-mermaid-\_r_bsn\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_bsn\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_bsn\_ .rough-node .label,#chatgpt-mermaid-\_r_bsn\_ .node .label,#chatgpt-mermaid-\_r_bsn\_ .image-shape .label,#chatgpt-mermaid-\_r_bsn\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_bsn\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_bsn\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bsn\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bsn\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_bsn\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_bsn\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bsn\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bsn\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bsn\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_bsn\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_bsn\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bsn\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bsn\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_bsn\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_bsn\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_bsn\_ .icon-shape,#chatgpt-mermaid-\_r_bsn\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_bsn\_ .icon-shape p,#chatgpt-mermaid-\_r_bsn\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_bsn\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_bsn\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_bsn\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_bsn\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_bsn\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_bsn\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_bsn\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_bsn\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_bsn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bsn\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_bsn\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_bsn\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_bsn\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bsn\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_bsn\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_bsn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bsn\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_bsn\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_bsn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bsn\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_bsn\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_bsn\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bsn\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_bsn\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_bsn\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_bsn\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_bsn\_ .node rect,#chatgpt-mermaid-\_r_bsn\_ .node circle,#chatgpt-mermaid-\_r_bsn\_ .node ellipse,#chatgpt-mermaid-\_r_bsn\_ .node polygon,#chatgpt-mermaid-\_r_bsn\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_bsn\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_bsn\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_bsn\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_bsn\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_bsn\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Publish messageBegin SQLite transactionIdentity already exists?Allocate partition offsetInsert messageCommitSame routing and payload?Return existing messageReject conflicting identityReturn persisted messageNoYesYesNo

If a publisher retries after an uncertain response, the same identity and payload return the existing record instead of allocating a new offset.

The deduplication history is retained indefinitely in this model.

### **10.11 Actual consumer ownership**

```python
def claim(self, g, p):
    key(g)

    if (
        type(p) is not int
        or not 0 <= p < self.partitions
    ):
        raise ValueError('partition')

    with tx(self.path) as c:
        c.execute(
            '''
            INSERT OR IGNORE INTO groups
            VALUES(?,?,0,0,0)
            ''',
            (g, p)
        )

        c.execute(
            '''
            UPDATE groups
            SET epoch=epoch+1
            WHERE g=? AND p=?
            ''',
            (g, p)
        )

        return c.execute(
            '''
            SELECT epoch FROM groups
            WHERE g=? AND p=?
            ''',
            (g, p)
        ).fetchone()[0]
```

Every claim advances the durable ownership epoch.

This models trusted administrative takeover. It does not implement a distributed membership coordinator, lease expiration or automatic failure detection.

### **10.12 Ownership validation**

```python
def _state(self, c, g, p, epoch):
    r = c.execute(
        '''
        SELECT next,epoch,attempts
        FROM groups
        WHERE g=? AND p=?
        ''',
        (g, p)
    ).fetchone()

    if (
        not r
        or type(epoch) is not int
        or r[1] != epoch
    ):
        raise ValueError('stale ownership')

    return r
```

An old consumer cannot successfully acknowledge through the broker after another claim changes its ownership epoch.

### **10.13 Actual polling**

```python
def poll(self, g, p, epoch):
    with tx(self.path) as c:
        o, _, _ = self._state(
            c, g, p, epoch
        )

        r = c.execute(
            '''
            SELECT p,o,id,k,body
            FROM messages
            WHERE p=? AND o=?
            ''',
            (p, o)
        ).fetchone()

        if r:
            c.execute(
                '''
                UPDATE groups
                SET attempts=attempts+1
                WHERE g=? AND p=?
                ''',
                (g, p)
            )

        return Message(*r) if r else None
```

Polling does not advance the checkpoint.

Repeated polling before acknowledgement returns the same message and increments its attempt counter.

This deliberately models redelivery without implementing visibility timers or delivery leases.

### **10.14 Actual acknowledgement**

The implementation first validates that the message is exactly the current record for the group and partition.

```python
def _current(self, c, g, m, epoch):
    o, _, attempts = self._state(
        c, g, m.partition, epoch
    )

    r = c.execute(
        '''
        SELECT p,o,id,k,body
        FROM messages
        WHERE p=? AND o=?
        ''',
        (m.partition, o)
    ).fetchone()

    if (
        not r
        or Message(*r) != m
        or attempts < 1
    ):
        raise ValueError('not current delivery')

    return attempts
```

Checkpoint advancement:

```python
def _advance(self, c, g, p):
    c.execute(
        '''
        UPDATE groups
        SET next=next+1, attempts=0
        WHERE g=? AND p=?
        ''',
        (g, p)
    )
```

Acknowledgement:

```python
def ack(self, g, m, epoch):
    with tx(self.path) as c:
        self._current(c, g, m, epoch)
        self._advance(c, g, m.partition)
```

The validation and checkpoint advancement share one local transaction.

### **10.15 Consumer progress simulation**

### **Consumer checkpoint and fencing model**

Offset 0

Offset 1

Offset 2

Offset 3

Offset 4

Next offset

# **0**

Owner epoch

# **1**

Attempts

# **0**

Poll message

Acknowledge

Change owner

Lose delivery

Consumer A owns partition 0

Reset simulationEducational visualization of the broker's sequential checkpoint and ownership rules, not a live broker connection.

### **10.16 Actual retry and dead-letter behavior**

```python
def reject(
    self, g, m, epoch,
    reason, max_attempts=3
):
    key(reason)

    if (
        type(max_attempts) is not int
        or max_attempts < 1
    ):
        raise ValueError('attempts')

    with tx(self.path) as c:
        if self._current(
            c, g, m, epoch
        ) < max_attempts:
            return False

        c.execute(
            'INSERT INTO dead VALUES(?,?,?,?)',
            (
                g,
                m.partition,
                m.offset,
                reason
            )
        )

        self._advance(c, g, m.partition)

        return True
```

Before the threshold, the checkpoint remains unchanged and the message can be polled again.

At the threshold, the dead-letter reference and checkpoint advancement are committed atomically.

The original message remains in the retained message table.

This is not a timed retry scheduler. It also does not provide a complete dead-letter replay administration interface.

### **10.17 Replay**

A newly created consumer group starts at offset zero.

```python
epoch = broker.claim(
    "reconciliation-replay-001",
    partition
)
```

The original group retains its existing checkpoint.

The implementation does not support arbitrary checkpoint rewinds, retention gaps or time-based replay.

## **11. Actual CDC, event-store and cache integration**

### **11.1 Publication from committed CDC transactions**

The inherited CDC source represents each committed transaction as a `Batch`:

```python
@dataclass(frozen=True)
class Batch:
    history: str
    pos: int
    operation: str
    changes: tuple
```

A transfer-like update can therefore carry multiple changes inside one message.

```json
{
  "history": "H1",
  "pos": 101,
  "operation": "TRANSFER-1001",
  "changes": [
    ["account:A", 10000, 7500],
    ["account:B", 5000, 7500]
  ]
}
```

Publishing the complete envelope preserves the source transaction's grouping.

### **11.2 Actual durable publication pump**

```python
def pump(self, source, limit=100):
    with tx(self.path) as c:
        r = c.execute(
            '''
            SELECT pos FROM publication
            WHERE history=?
            ''',
            (source.history,)
        ).fetchone()

        pos = r[0] if r else 0

        for b in source.read(pos, limit):
            if (
                b.history != source.history
                or b.pos != pos + 1
            ):
                raise ValueError('source gap')

            self._append(
                c,
                'cdc:' + b.history + ':' + str(b.pos),
                'cdc:' + b.history,
                asdict(b)
            )

            pos = b.pos

        c.execute(
            '''
            INSERT INTO publication VALUES(?,?)
            ON CONFLICT(history)
            DO UPDATE SET pos=excluded.pos
            ''',
            (source.history, pos)
        )

        return pos
```

The publication identity is derived from source history and committed transaction position.

All transactions from one source history use the same routing key, preserving source order within a single broker partition.

### **11.3 Publication atomicity boundary**

**Source SQLite database**

Authoritative rows + committed CDC journal

Existing source transaction boundary

&#x20;Read committed journal

**Broker SQLite transaction**

Append messages

Advance publication cursor

Both broker-side operations commit or roll back together.

This eliminates a separate broker-publication versus publication-checkpoint transaction window within the educational broker.

It does not establish atomicity across the source and broker databases.

The source journal is already committed and retained, allowing the pump to read it again if necessary.

### **11.4 Why use one partition per source history?**

The inherited CDC target requires:

\\[ Position\_{incoming}=Position\_{applied}+1 \\]

Distributing one history across multiple independently consumed partitions could violate this ordering requirement.

The implementation chooses a conservative ordering model.

**Trade-off:** A high-volume source history cannot scale its invalidation processing across multiple partitions without a redesigned ordering and dependency model.

Furthermore, hash routing can place unrelated histories or generic messages in the same partition. The cache adapter requires a dedicated compatible stream on its partition; it does not implement filtering or multiplexed subscription routing.

### **11.5 Actual cache consumer adapter**

```python
def consume_cache(
    broker, cache, group,
    epoch, fail_after=False
):
    p = broker.route(
        'cdc:' + cache.source.history
    )

    m = broker.poll(group, p, epoch)

    if m is None:
        return False

    d = json.loads(m.payload)

    b = Batch(
        d['history'],
        d['pos'],
        d['operation'],
        tuple(tuple(x) for x in d['changes'])
    )

    if (
        m.identity !=
            'cdc:' + b.history + ':' + str(b.pos)
        or m.routing != 'cdc:' + b.history
        or b.history != cache.source.history
    ):
        raise ValueError('wrong stream')

    cache.apply(b)

    if fail_after:
        raise RuntimeError(
            'effect committed; ack lost'
        )

    broker.ack(group, m, epoch)

    return True
```

The adapter invokes the actual inherited `Cache.apply()` implementation.

That method durably applies the CDC batch to its target, validates receipts and invalidates affected volatile cache entries.

### **11.6 End-to-end pipeline**

CDC TargetCache consumerBrokerCDC SourceEventStoreCDC TargetCache consumerBrokerCDC SourceEventStore#chatgpt-mermaid-\_r_c01\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_c01\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_c01\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_c01\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_c01\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c01\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_c01\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_c01\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_c01\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_c01\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_c01\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_c01\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c01\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c01\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_c01\_ p{margin:0;}#chatgpt-mermaid-\_r_c01\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_c01\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c01\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c01\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_c01\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c01\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_c01\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_c01\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_c01\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_c01\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c01\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_c01\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_c01\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_c01\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_c01\_ .labelText,#chatgpt-mermaid-\_r_c01\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_c01\_ .loopText,#chatgpt-mermaid-\_r_c01\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_c01\_ .sectionTitle,#chatgpt-mermaid-\_r_c01\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_c01\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_c01\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_c01\_ .noteText,#chatgpt-mermaid-\_r_c01\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_c01\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_c01\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_c01\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_c01\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_c01\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_c01\_ .actor-man circle,#chatgpt-mermaid-\_r_c01\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_c01\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_c01\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_c01\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_c01\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_c01\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_c01\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c01\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_c01\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_c01\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_c01\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c01\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_c01\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_c01\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c01\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_c01\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_c01\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c01\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_c01\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c01\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Import committed domain eventsCommit rows and journalPublish transaction envelopeCommit message and publication cursorPoll current offsetCDC transaction envelopeApply batchCommit rows, receipt and checkpointAppliedInvalidate volatile cacheAcknowledgeAdvance consumer checkpoint

### **11.7 Actual lost-acknowledgement test**

The new regression suite executes this schedule:

```plaintext
1. Cache a missing record.
2. Commit a new source record.
3. Publish its CDC batch.
4. Consume and apply the batch.
5. Inject failure before broker acknowledgement.
6. Verify broker checkpoint remains unchanged.
7. Verify cache reads the updated value.
8. Redeliver the same message.
9. Verify inherited CDC receipt detects duplicate.
10. Acknowledge and advance broker checkpoint.
```

The test passed.

The target effect is not repeated because the inherited CDC target recognizes the identical committed batch.

### **11.8 Three independent progress positions**

The integrated pipeline has three distinct progress boundaries.

| Position                   | Meaning                              |
| -------------------------- | ------------------------------------ |
| Source journal head        | Latest committed source transaction  |
| Broker publication cursor  | Latest source transaction published  |
| Target CDC checkpoint      | Latest transaction applied to target |
| Broker consumer checkpoint | Next broker offset to consume        |

The broker consumer checkpoint and source transaction position are different numbering domains.

For example, source transaction position 1 may correspond to broker offset 0.

### **11.9 Failure analysis**

| Failure boundary                            | Expected recovery                         |
| ------------------------------------------- | ----------------------------------------- |
| Source commits before pump                  | Read committed source journal later       |
| Broker transaction fails                    | Publication and cursor roll back together |
| Broker response is uncertain                | Retry stable message identity             |
| Consumer polls and stops                    | Poll current offset again                 |
| Target transaction fails                    | Retry batch                               |
| Target commits and acknowledgement is lost  | Replay through target receipt             |
| Consumer ownership changes                  | Reject stale broker acknowledgement       |
| Cache application is interrupted internally | Discard cache instance and reconstruct    |
| Source history is incompatible              | Reject and investigate                    |

The cache interruption case is important. The inherited cache can be left inconsistent if execution stops after its durable target commit but before volatile invalidation finishes.

The new messaging adapter does not automatically repair that inherited failure window.

### **11.10 Integration correctness boundary**

The tested model supports:

- Durable local publication.
- Stable publication identities.
- Ordered CDC envelope processing.
- Durable consumer progress.
- Duplicate-safe CDC target application.
- Replay after an injected lost acknowledgement.

It does not establish:

- Exactly-once arbitrary external effects.
- Atomic broker and target transactions.
- Distributed consensus-backed broker durability.
- Network-level delivery guarantees.
- Global financial transaction atomicity.

The implementation demonstrates why these distinctions matter rather than hiding them behind an exactly-once label.

## **12. Performance engineering, observability and diagnostics**

### **12.1 Messaging bottleneck hierarchy**

\#chatgpt-mermaid-\_r_c06\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_c06\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_c06\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_c06\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_c06\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c06\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_c06\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_c06\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_c06\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_c06\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_c06\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_c06\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c06\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c06\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_c06\_ p{margin:0;}#chatgpt-mermaid-\_r_c06\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c06\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c06\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c06\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_c06\_ .label text,#chatgpt-mermaid-\_r_c06\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c06\_ .node rect,#chatgpt-mermaid-\_r_c06\_ .node circle,#chatgpt-mermaid-\_r_c06\_ .node ellipse,#chatgpt-mermaid-\_r_c06\_ .node polygon,#chatgpt-mermaid-\_r_c06\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_c06\_ .rough-node .label text,#chatgpt-mermaid-\_r_c06\_ .node .label text,#chatgpt-mermaid-\_r_c06\_ .image-shape .label,#chatgpt-mermaid-\_r_c06\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_c06\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_c06\_ .rough-node .label,#chatgpt-mermaid-\_r_c06\_ .node .label,#chatgpt-mermaid-\_r_c06\_ .image-shape .label,#chatgpt-mermaid-\_r_c06\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_c06\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_c06\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c06\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c06\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_c06\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_c06\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_c06\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c06\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c06\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_c06\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_c06\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c06\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c06\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_c06\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c06\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_c06\_ .icon-shape,#chatgpt-mermaid-\_r_c06\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_c06\_ .icon-shape p,#chatgpt-mermaid-\_r_c06\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_c06\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_c06\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c06\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_c06\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_c06\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_c06\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_c06\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_c06\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_c06\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c06\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_c06\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_c06\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_c06\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c06\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_c06\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_c06\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c06\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_c06\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_c06\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c06\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_c06\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c06\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_c06\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_c06\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_c06\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_c06\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_c06\_ .node rect,#chatgpt-mermaid-\_r_c06\_ .node circle,#chatgpt-mermaid-\_r_c06\_ .node ellipse,#chatgpt-mermaid-\_r_c06\_ .node polygon,#chatgpt-mermaid-\_r_c06\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_c06\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_c06\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_c06\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_c06\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c06\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}End-to-end latency increaseWhere is time accumulating?Producer bufferingBroker ingressReplicationConsumer backlogDownstream databaseBatching and networkanalysisCPU, disk and requestqueuesReplica lag and bandwidthPartition skew andprocessing rateExecution plans, locks andtransaction latency

A messaging backlog is often a symptom of downstream database problems rather than a broker defect.

For example, a SQL Server execution-plan regression can reduce payment-worker throughput, which then increases consumer lag, queue residence time and retry pressure.

### **12.2 BankDDS implementation complexity**

| Operation                   | Approximate complexity                                    |
| --------------------------- | --------------------------------------------------------- |
| Routing                     | \\(O(K)\\) hashing key bytes                              |
| Identity lookup             | Indexed \\(O(\log N)\\)                                   |
| Partition offset allocation | Indexed maximum lookup                                    |
| Message append              | Indexed insertion plus durable commit                     |
| Consumer claim              | Indexed group lookup and update                           |
| Poll                        | Indexed message lookup and attempt update                 |
| Acknowledgement             | Indexed validation and checkpoint update                  |
| CDC publication             | Batch serialization and indexed inserts                   |
| Cache application           | Inherited CDC processing and target-state materialization |
| Replay                      | Linear in number of consumed messages                     |

The single SQLite writer boundary limits concurrency.

Unlike Kafka, this educational broker does not implement segment files, sparse offset indexes, sequential batch-file append or zero-copy network delivery.

### **12.3 Producer metrics**

```plaintext
messaging_publish_requests_total
messaging_publish_success_total
messaging_publish_failures_total
messaging_publish_retries_total
messaging_publish_duration_seconds
messaging_publish_batch_size
messaging_publish_payload_bytes
messaging_producer_buffer_bytes
messaging_identity_conflicts_total
```

### **12.4 Broker metrics**

```plaintext
messaging_messages_in_total
messaging_messages_out_total
messaging_bytes_in_total
messaging_bytes_out_total
messaging_partition_log_end_offset
messaging_partition_earliest_offset
messaging_partition_storage_bytes
messaging_replication_lag
messaging_under_replicated_partitions
messaging_request_queue_duration_seconds
messaging_disk_free_bytes
```

### **12.5 Consumer metrics**

```plaintext
messaging_consumer_checkpoint
messaging_consumer_lag_messages
messaging_consumer_lag_seconds
messaging_consumer_processing_duration_seconds
messaging_consumer_redeliveries_total
messaging_consumer_ack_failures_total
messaging_consumer_rebalances_total
messaging_consumer_stale_epoch_rejections_total
messaging_dead_letter_total
messaging_business_commit_total
messaging_business_duplicate_total
```

These are proposed instrumentation contracts, not implemented Prometheus exporters in BankDDS.

### **12.6 Offset lag versus time lag**

\\[ Lag\_{messages}=LEO-Checkpoint \\]

A backlog of 100,000 messages may represent one second of data for a high-volume partition or several hours for a low-volume partition.

Measure both message-count lag and the age of the oldest relevant unprocessed event.

For Kafka, raw offset differences are not always exact counts of deliverable application records because offsets can include gaps, control records or filtered transactional records.

### **12.7 Representative banking operations dashboard**

### **Payment messaging operations**

Synthetic telemetry

Publication throughput

# **50,000/s**

Consumer throughput

# **65,000/s**

Consumer backlog

# **18.4M**

Oldest event age

# **12.3 min**

Redelivery rate

# **0.24%**

Dead-letter messages

# **37**

IncomingProcessed

15K/s30K/s45K/s60K/s75K/s10:0010:0510:1010:1510:2010:2510:30

Illustrative downstream failure and subsequent backlog recovery.

### **12.8 Prometheus monitoring examples**

Consumer processing rate:

```promql
sum(
  rate(messaging_business_commit_total[5m])
)
```

Redelivery ratio:

```promql
sum(rate(messaging_consumer_redeliveries_total[5m]))
/
sum(rate(messaging_consumer_deliveries_total[5m]))
```

Estimated backlog recovery time:

```promql
sum(messaging_consumer_lag_messages)
/
(
  sum(rate(messaging_business_commit_total[5m]))
  -
  sum(rate(messaging_messages_in_total[5m]))
)
```

The recovery calculation is meaningful only when the denominator is positive and both rates describe the same workload scope.

Do not aggregate unrelated consumer groups into the calculation without adjusting the arrival-rate model.

### **12.9 Distributed tracing**

\#chatgpt-mermaid-\_r_c1p\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_c1p\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_c1p\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_c1p\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_c1p\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c1p\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_c1p\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_c1p\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_c1p\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_c1p\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_c1p\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_c1p\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c1p\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c1p\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_c1p\_ p{margin:0;}#chatgpt-mermaid-\_r_c1p\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c1p\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c1p\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c1p\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_c1p\_ .label text,#chatgpt-mermaid-\_r_c1p\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c1p\_ .node rect,#chatgpt-mermaid-\_r_c1p\_ .node circle,#chatgpt-mermaid-\_r_c1p\_ .node ellipse,#chatgpt-mermaid-\_r_c1p\_ .node polygon,#chatgpt-mermaid-\_r_c1p\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_c1p\_ .rough-node .label text,#chatgpt-mermaid-\_r_c1p\_ .node .label text,#chatgpt-mermaid-\_r_c1p\_ .image-shape .label,#chatgpt-mermaid-\_r_c1p\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_c1p\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_c1p\_ .rough-node .label,#chatgpt-mermaid-\_r_c1p\_ .node .label,#chatgpt-mermaid-\_r_c1p\_ .image-shape .label,#chatgpt-mermaid-\_r_c1p\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_c1p\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_c1p\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c1p\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c1p\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_c1p\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_c1p\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_c1p\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c1p\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c1p\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_c1p\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_c1p\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c1p\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c1p\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_c1p\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c1p\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_c1p\_ .icon-shape,#chatgpt-mermaid-\_r_c1p\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_c1p\_ .icon-shape p,#chatgpt-mermaid-\_r_c1p\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_c1p\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_c1p\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c1p\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_c1p\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_c1p\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_c1p\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_c1p\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_c1p\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_c1p\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c1p\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_c1p\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_c1p\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_c1p\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c1p\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_c1p\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_c1p\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c1p\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_c1p\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_c1p\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c1p\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_c1p\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c1p\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_c1p\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_c1p\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_c1p\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_c1p\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_c1p\_ .node rect,#chatgpt-mermaid-\_r_c1p\_ .node circle,#chatgpt-mermaid-\_r_c1p\_ .node ellipse,#chatgpt-mermaid-\_r_c1p\_ .node polygon,#chatgpt-mermaid-\_r_c1p\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_c1p\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_c1p\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_c1p\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_c1p\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c1p\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Payment API spanSQL transaction spanOutbox publication spanBroker publish spanConsumer processing spanLedger commit spanBroker acknowledgementspanTrace context

Asynchronous messaging often requires trace-context propagation and span links rather than treating every consumer as a conventional synchronous child call.

Useful attributes include destination, operation, partition, delivery attempt and consumer group.

Do not expose sensitive payment payloads, account numbers or authentication data in ordinary telemetry.

### **12.10 Poison-message blocking model**

Assume one ordered partition receives 4,000 messages/s.

A poison message blocks processing for 15 minutes.

\\[ Backlog=4000\times900 =3,600,000 \\]

If the partition subsequently processes 6,000 messages/s:

\\[ T\_{recovery}= \frac{3,600,000}{6000-4000} =1800s \\]

A 15-minute blocking incident requires another 30 minutes of recovery.

### **12.11 Performance optimization matrix**

| Bottleneck                    | Engineering response                   |
| ----------------------------- | -------------------------------------- |
| Producer network round trips  | Batching and asynchronous publication  |
| Excessive serialization cost  | Compact schemas and profiling          |
| Broker disk pressure          | Storage sizing, retention, batching    |
| Replication lag               | Network and replica capacity           |
| Partition skew                | Review routing and ordering domains    |
| Consumer CPU saturation       | Bounded concurrency and scaling        |
| Database transaction latency  | Execution-plan and lock analysis       |
| Repeated duplicate processing | Efficient transactional inbox          |
| Rebalance churn               | Membership and processing-time tuning  |
| Retry storms                  | Backoff, jitter, circuit breakers      |
| Poison messages               | Controlled quarantine and repair       |
| Retention exhaustion          | Archive, rebuild and capacity planning |

### **12.12 Actual measurement boundary**

The executed BankDDS suite completed 195 tests in 5.191 seconds.

This measures regression-suite runtime, not message throughput or broker latency.

No native broker benchmark, network load test, distributed concurrency benchmark or storage saturation experiment was executed.

## **13. Enterprise banking messaging scenarios**

### **13.1 Payment orchestration**

\#chatgpt-mermaid-\_r_c1s\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_c1s\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_c1s\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_c1s\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_c1s\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c1s\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_c1s\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_c1s\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_c1s\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_c1s\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_c1s\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_c1s\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c1s\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c1s\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_c1s\_ p{margin:0;}#chatgpt-mermaid-\_r_c1s\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c1s\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c1s\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c1s\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_c1s\_ .label text,#chatgpt-mermaid-\_r_c1s\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c1s\_ .node rect,#chatgpt-mermaid-\_r_c1s\_ .node circle,#chatgpt-mermaid-\_r_c1s\_ .node ellipse,#chatgpt-mermaid-\_r_c1s\_ .node polygon,#chatgpt-mermaid-\_r_c1s\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_c1s\_ .rough-node .label text,#chatgpt-mermaid-\_r_c1s\_ .node .label text,#chatgpt-mermaid-\_r_c1s\_ .image-shape .label,#chatgpt-mermaid-\_r_c1s\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_c1s\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_c1s\_ .rough-node .label,#chatgpt-mermaid-\_r_c1s\_ .node .label,#chatgpt-mermaid-\_r_c1s\_ .image-shape .label,#chatgpt-mermaid-\_r_c1s\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_c1s\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_c1s\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c1s\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c1s\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_c1s\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_c1s\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_c1s\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c1s\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c1s\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_c1s\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_c1s\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c1s\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c1s\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_c1s\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c1s\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_c1s\_ .icon-shape,#chatgpt-mermaid-\_r_c1s\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_c1s\_ .icon-shape p,#chatgpt-mermaid-\_r_c1s\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_c1s\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_c1s\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c1s\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_c1s\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_c1s\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_c1s\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_c1s\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_c1s\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_c1s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c1s\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_c1s\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_c1s\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_c1s\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c1s\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_c1s\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_c1s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c1s\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_c1s\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_c1s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c1s\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_c1s\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c1s\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_c1s\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_c1s\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_c1s\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_c1s\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_c1s\_ .node rect,#chatgpt-mermaid-\_r_c1s\_ .node circle,#chatgpt-mermaid-\_r_c1s\_ .node ellipse,#chatgpt-mermaid-\_r_c1s\_ .node polygon,#chatgpt-mermaid-\_r_c1s\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_c1s\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_c1s\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_c1s\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_c1s\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c1s\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Payment requestedValidate requestAuthorize and reserve fundsPublish PaymentAuthorizedLedger postingPublish PaymentPostedSettlement instructionExternal settlementSettlement confirmationReconciliationReject paymentUnknown outcomeinvestigation

Every transition requires a durable business state and stable operation identity.

The message broker transports work and facts. The authoritative payment state machine determines which business transitions are valid.

### **13.2 Payment state model**

| State              | Meaning                                            |
| ------------------ | -------------------------------------------------- |
| Received           | Request durably accepted                           |
| Authorized         | Funds or authorization reserved                    |
| Posted             | Authoritative ledger posting completed             |
| Settlement pending | External settlement requested                      |
| Settled            | Trusted settlement confirmation received           |
| Rejected           | Business validation failed                         |
| Unknown            | External outcome cannot yet be established         |
| Reversed           | Explicit compensating financial operation recorded |

A timeout should not automatically transition a payment to rejected when its actual external outcome remains unknown.

### **13.3 Duplicate payment scenario**

Consider an SGD 750 transfer from account A to account B.

Before posting

Account A

**SGD 2,000**

Account B

**SGD 1,000**

Total

**SGD 3,000**

After one valid posting

Account A

**SGD 1,250**

Account B

**SGD 1,750**

Total

**SGD 3,000**

If a duplicate message causes the transfer to execute again:

| Account | Correct   | Duplicate posting |
| ------- | --------- | ----------------- |
| A       | SGD 1,250 | SGD 500           |
| B       | SGD 1,750 | SGD 2,500         |
| Total   | SGD 3,000 | SGD 3,000         |

The aggregate balance remains unchanged even though the payment was executed twice.

This demonstrates why aggregate conservation alone cannot detect every financial correctness violation.

Reconciliation must also validate payment identity, expected posting count, amount, currency and authoritative business state.

### **13.4 Double-entry ledger messaging**

For every financial posting, debit and credit entries must balance within the relevant currency and accounting boundary.

\\[ \sum Debit=\sum Credit \\]

A broker message should request or describe an atomic ledger posting rather than independently instructing unrelated workers to apply each side without a coordination protocol.

### **13.5 Settlement integration and unknown outcomes**

Settlement providerPayment serviceSettlement providerPayment service#chatgpt-mermaid-\_r_c2d\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_c2d\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_c2d\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_c2d\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_c2d\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c2d\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_c2d\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_c2d\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_c2d\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_c2d\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_c2d\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_c2d\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c2d\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c2d\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_c2d\_ p{margin:0;}#chatgpt-mermaid-\_r_c2d\_ .actor{stroke:rgb(31, 78, 148);fill:rgb(9, 23, 44);stroke-width:1;}#chatgpt-mermaid-\_r_c2d\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c2d\_ rect.note[data-look="neo"]{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c2d\_ text.actor>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_c2d\_ .actor-line{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c2d\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_c2d\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_c2d\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_c2d\_ [id$="-arrowhead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_c2d\_ .sequenceNumber{fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c2d\_ [id$="-sequencenumber"]{fill:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_c2d\_ [id$="-crosshead"] path{fill:rgb(154, 154, 154);stroke:rgb(154, 154, 154);}#chatgpt-mermaid-\_r_c2d\_ .messageText{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_c2d\_ .labelBox{stroke:rgba(255, 255, 255, 0.15);fill:rgb(0, 0, 0);filter:none;}#chatgpt-mermaid-\_r_c2d\_ .labelText,#chatgpt-mermaid-\_r_c2d\_ .labelText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_c2d\_ .loopText,#chatgpt-mermaid-\_r_c2d\_ .loopText>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_c2d\_ .sectionTitle,#chatgpt-mermaid-\_r_c2d\_ .sectionTitle>tspan{fill:rgb(237, 237, 237);stroke:none;}#chatgpt-mermaid-\_r_c2d\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(255, 255, 255, 0.15);fill:rgba(255, 255, 255, 0.15);}#chatgpt-mermaid-\_r_c2d\_ .note{stroke:rgb(58, 132, 63);fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_c2d\_ .noteText,#chatgpt-mermaid-\_r_c2d\_ .noteText>tspan{fill:rgb(237, 237, 237);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_c2d\_ .activation0{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_c2d\_ .activation1{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_c2d\_ .activation2{fill:rgb(48, 48, 48);stroke:hsl(0, 0%, 8.8235294118%);}#chatgpt-mermaid-\_r_c2d\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_c2d\_ .actorPopupMenuPanel{position:absolute;fill:rgb(9, 23, 44);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_c2d\_ .actor-man circle,#chatgpt-mermaid-\_r_c2d\_ line{fill:rgb(9, 23, 44);stroke-width:2px;}#chatgpt-mermaid-\_r_c2d\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_c2d\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_c2d\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_c2d\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_c2d\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_c2d\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c2d\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_c2d\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_c2d\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_c2d\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c2d\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_c2d\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_c2d\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c2d\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_c2d\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_c2d\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c2d\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_c2d\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c2d\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Outcome unknownSettlement request with stable IDAccept settlementResponse lostQuery original settlement identityConfirm existing settlementRecord authoritative outcome

Blindly creating a new settlement request with a new identity can duplicate the external payment.

Recovery must use the provider's supported idempotency and status-inquiry contract.

### **13.6 Saga orchestration**

A saga coordinates a sequence of independently committed business transactions.

\#chatgpt-mermaid-\_r_c2e\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_c2e\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_c2e\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_c2e\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_c2e\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c2e\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_c2e\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_c2e\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_c2e\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_c2e\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_c2e\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_c2e\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c2e\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c2e\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_c2e\_ p{margin:0;}#chatgpt-mermaid-\_r_c2e\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c2e\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c2e\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c2e\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_c2e\_ .label text,#chatgpt-mermaid-\_r_c2e\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c2e\_ .node rect,#chatgpt-mermaid-\_r_c2e\_ .node circle,#chatgpt-mermaid-\_r_c2e\_ .node ellipse,#chatgpt-mermaid-\_r_c2e\_ .node polygon,#chatgpt-mermaid-\_r_c2e\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_c2e\_ .rough-node .label text,#chatgpt-mermaid-\_r_c2e\_ .node .label text,#chatgpt-mermaid-\_r_c2e\_ .image-shape .label,#chatgpt-mermaid-\_r_c2e\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_c2e\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_c2e\_ .rough-node .label,#chatgpt-mermaid-\_r_c2e\_ .node .label,#chatgpt-mermaid-\_r_c2e\_ .image-shape .label,#chatgpt-mermaid-\_r_c2e\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_c2e\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_c2e\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c2e\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c2e\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_c2e\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_c2e\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_c2e\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c2e\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c2e\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_c2e\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_c2e\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c2e\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c2e\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_c2e\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c2e\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_c2e\_ .icon-shape,#chatgpt-mermaid-\_r_c2e\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_c2e\_ .icon-shape p,#chatgpt-mermaid-\_r_c2e\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_c2e\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_c2e\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c2e\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_c2e\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_c2e\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_c2e\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_c2e\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_c2e\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_c2e\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c2e\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_c2e\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_c2e\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_c2e\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c2e\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_c2e\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_c2e\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c2e\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_c2e\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_c2e\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c2e\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_c2e\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c2e\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_c2e\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_c2e\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_c2e\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_c2e\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_c2e\_ .node rect,#chatgpt-mermaid-\_r_c2e\_ .node circle,#chatgpt-mermaid-\_r_c2e\_ .node ellipse,#chatgpt-mermaid-\_r_c2e\_ .node polygon,#chatgpt-mermaid-\_r_c2e\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_c2e\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_c2e\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_c2e\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_c2e\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c2e\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Reserve fundsCreate paymentSubmit settlementCompleteRelease reservationInvestigate or compensate

Compensation is a new business operation, not necessarily a physical rollback.

A financial reversal may require its own ledger entries, approvals, audit history and regulatory treatment.

### **13.7 Fraud detection**

A fraud pipeline may consume:

```plaintext
PaymentRequested
PaymentAuthorized
PaymentRejected
CustomerDeviceChanged
MerchantRiskUpdated
AccountActivityRecorded
```

The consumer must account for duplicate events, late events, event-time windows and changing feature versions.

An asynchronous fraud feature pipeline should not silently be treated as a synchronous authorization control.

### **13.8 Regulatory reporting**

Regulatory projections require evidence of completeness and reproducibility.

Important metadata includes:

| Metadata                | Purpose                               |
| ----------------------- | ------------------------------------- |
| Source history          | Identify authoritative lineage        |
| Transaction position    | Define captured boundary              |
| Event schema version    | Reproduce interpretation              |
| Processing checkpoint   | Establish projection progress         |
| Reporting cutoff        | Define included financial period      |
| Reconciliation evidence | Validate completeness and correctness |

A reporting pipeline that has consumed every currently available broker message may still be incomplete if source CDC publication is delayed.

### **13.9 End-of-day processing**

Suppose a bank generates 500 million messages during a business day.

With average serialized size 1 KiB:

\\[ 500,000,000\times1024=512GB \\]

At 50,000 messages/s, replay requires at least:

\\[ \frac{500,000,000}{50,000} =10,000s \\]

Approximately 2 hours and 47 minutes.

This excludes database writes, retries, validation, startup, replication and competing workloads.

An end-of-day deadline of two hours would require higher effective throughput, incremental projections or an alternative reconstruction strategy.

### **13.10 Financial reconciliation across boundaries**

A complete messaging reconciliation should compare independent evidence from:

\#chatgpt-mermaid-\_r_c2v\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_c2v\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_c2v\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_c2v\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_c2v\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c2v\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_c2v\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_c2v\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_c2v\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_c2v\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_c2v\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_c2v\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c2v\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c2v\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_c2v\_ p{margin:0;}#chatgpt-mermaid-\_r_c2v\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c2v\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c2v\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c2v\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_c2v\_ .label text,#chatgpt-mermaid-\_r_c2v\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c2v\_ .node rect,#chatgpt-mermaid-\_r_c2v\_ .node circle,#chatgpt-mermaid-\_r_c2v\_ .node ellipse,#chatgpt-mermaid-\_r_c2v\_ .node polygon,#chatgpt-mermaid-\_r_c2v\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_c2v\_ .rough-node .label text,#chatgpt-mermaid-\_r_c2v\_ .node .label text,#chatgpt-mermaid-\_r_c2v\_ .image-shape .label,#chatgpt-mermaid-\_r_c2v\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_c2v\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_c2v\_ .rough-node .label,#chatgpt-mermaid-\_r_c2v\_ .node .label,#chatgpt-mermaid-\_r_c2v\_ .image-shape .label,#chatgpt-mermaid-\_r_c2v\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_c2v\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_c2v\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c2v\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c2v\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_c2v\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_c2v\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_c2v\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c2v\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c2v\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_c2v\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_c2v\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c2v\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c2v\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_c2v\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c2v\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_c2v\_ .icon-shape,#chatgpt-mermaid-\_r_c2v\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_c2v\_ .icon-shape p,#chatgpt-mermaid-\_r_c2v\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_c2v\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_c2v\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c2v\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_c2v\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_c2v\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_c2v\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_c2v\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_c2v\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_c2v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c2v\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_c2v\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_c2v\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_c2v\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c2v\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_c2v\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_c2v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c2v\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_c2v\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_c2v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c2v\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_c2v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c2v\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_c2v\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_c2v\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_c2v\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_c2v\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_c2v\_ .node rect,#chatgpt-mermaid-\_r_c2v\_ .node circle,#chatgpt-mermaid-\_r_c2v\_ .node ellipse,#chatgpt-mermaid-\_r_c2v\_ .node polygon,#chatgpt-mermaid-\_r_c2v\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_c2v\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_c2v\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_c2v\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_c2v\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c2v\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Authoritative sourcePublication journalBroker recordsConsumer receiptsFinancial effectsExternal settlementReconcileReconcileReconcile

Useful invariants include:

\\[ ExpectedBusinessOperations = CompletedOperations +PendingOperations +RejectedOperations \\]

The categories must be mutually exclusive and defined over a consistent business boundary.

A broker's dead-letter count is not a substitute for unresolved-payment accounting.

## **14. Practical laboratories and actual regression testing**

### **14.1 Laboratory setup**

Download BankDDS v0.13.

```bash
unzip bankdds_v13.zip -d bankdds_v13
cd bankdds_v13

python3 -m unittest -v
```

Run only the new messaging tests:

```bash
python3 -m unittest -v test_messaging
```

The new implementation uses Python's standard library and the actual inherited SQLite transaction helper.

Use fresh database files when running the following examples.

### **14.2 Lab A — Create a persistent broker**

```python
from messaging import Broker

broker = Broker(
    "broker.db",
    partitions=3
)

message = broker.publish(
    "MSG-001",
    "ACCOUNT-1001",
    {
        "type": "PaymentRequested",
        "amountMinor": 75000
    }
)

print(message)
```

The message contains its deterministic partition, allocated offset, stable identity, routing key and serialized payload.

### **14.3 Lab B — Idempotent publication**

```python
duplicate = broker.publish(
    "MSG-001",
    "ACCOUNT-1001",
    {
        "type": "PaymentRequested",
        "amountMinor": 75000
    }
)

assert duplicate == message
```

The second publication returns the existing record.

### **14.4 Lab C — Conflicting identity**

```python
try:
    broker.publish(
        "MSG-001",
        "ACCOUNT-1001",
        {
            "type": "PaymentRequested",
            "amountMinor": 99999
        }
    )
except ValueError as error:
    print(error)
```

Expected:

```plaintext
identity conflict
```

The same message identity cannot be reused with a different payload.

### **14.5 Lab D — Partition ordering**

```python
second = broker.publish(
    "MSG-002",
    "ACCOUNT-1001",
    {
        "type": "PaymentAuthorized"
    }
)

assert second.partition == message.partition
assert second.offset == message.offset + 1
```

Messages using the same routing key share a partition.

### **14.6 Lab E — Consumer acknowledgement**

```python
partition = message.partition

epoch = broker.claim(
    "payment-workers",
    partition
)

received = broker.poll(
    "payment-workers",
    partition,
    epoch
)

assert received == message

broker.ack(
    "payment-workers",
    received,
    epoch
)

assert broker.checkpoint(
    "payment-workers",
    partition
) == 1
```

Acknowledgement advances the next-offset checkpoint.

### **14.7 Lab F — Redelivery**

```python
first = broker.poll(
    "payment-workers",
    partition,
    epoch
)

again = broker.poll(
    "payment-workers",
    partition,
    epoch
)

assert first == again
```

Without acknowledgement, the same message remains current.

### **14.8 Lab G — Independent consumer groups**

```python
audit_epoch = broker.claim(
    "audit-workers",
    partition
)

audit_message = broker.poll(
    "audit-workers",
    partition,
    audit_epoch
)

assert audit_message == message
```

The audit group starts at offset zero even though the payment group has already advanced.

### **14.9 Lab H — Stale consumer ownership**

```python
old_epoch = epoch

new_epoch = broker.claim(
    "payment-workers",
    partition
)

try:
    broker.ack(
        "payment-workers",
        first,
        old_epoch
    )
except ValueError as error:
    print(error)
```

Expected:

```plaintext
stale ownership
```

The previous ownership epoch is no longer valid.

### **14.10 Lab I — Persistent restart**

```python
reopened = Broker(
    "broker.db",
    partitions=3
)

assert reopened.checkpoint(
    "payment-workers",
    partition
) == 1
```

This reopens the actual persisted broker state.

It is a database-reopening test, not an abrupt process-termination or power-loss experiment.

### **14.11 Lab J — Controlled poison-message handling**

Use a fresh broker:

```python
poison_broker = Broker("poison.db")

poison = poison_broker.publish(
    "BAD-001",
    "ACCOUNT-1001",
    {"invalid": True}
)

p = poison.partition
e = poison_broker.claim("workers", p)

m = poison_broker.poll("workers", p, e)

assert not poison_broker.reject(
    "workers",
    m,
    e,
    "Invalid schema",
    max_attempts=2
)

m = poison_broker.poll("workers", p, e)

assert poison_broker.reject(
    "workers",
    m,
    e,
    "Invalid schema",
    max_attempts=2
)

assert poison_broker.checkpoint(
    "workers", p
) == 1
```

The original message is retained, while the dead-letter reference and consumer checkpoint advance together.

### **14.12 Lab K — Initialize the actual CDC/cache pipeline**

```python
from cdc import Source, Target
from caching import Cache
from messaging import Broker, consume_cache

source = Source("source.db")
target = Target("target.db")

target.bootstrap(source.snapshot())

cache = Cache(
    source,
    target,
    nodes=["A", "B"],
    capacity=100,
    ttl=30,
    clock=lambda: 0
)

broker = Broker("cdc-broker.db")
```

The source must initially be empty for this simple bootstrap-from-zero integration.

Use a dedicated broker stream for the CDC history.

### **14.13 Lab L — Publish a committed transaction envelope**

```python
source.mutate(
    "initial-balances",
    [
        ("account:A", 10000),
        ("account:B", 5000)
    ]
)

assert broker.pump(source) == 1

partition = broker.route(
    "cdc:" + source.history
)

epoch = broker.claim(
    "cache-workers",
    partition
)

assert consume_cache(
    broker,
    cache,
    "cache-workers",
    epoch
)

assert cache.get("account:A") == 10000
assert cache.get("account:B") == 5000
```

The actual source journal, broker and inherited cache target participate in the pipeline.

### **14.14 Lab M — Invalidation through messaging**

```python
source.mutate(
    "transfer-example",
    [
        ("account:A", 7500),
        ("account:B", 7500)
    ]
)

# Cached values can remain stale before consumption.
assert cache.get("account:A") == 10000

broker.pump(source)

consume_cache(
    broker,
    cache,
    "cache-workers",
    epoch
)

assert cache.get("account:A") == 7500
assert cache.get("account:B") == 7500
```

This is an educational CDC state mutation, not a complete financial transfer authorization or ledger implementation.

### **14.15 Lab N — Lost acknowledgement and idempotent recovery**

```python
source.mutate(
    "next-update",
    [("account:A", 7000)]
)

broker.pump(source)

before = broker.checkpoint(
    "cache-workers",
    partition
)

try:
    consume_cache(
        broker,
        cache,
        "cache-workers",
        epoch,
        fail_after=True
    )
except RuntimeError:
    pass

assert broker.checkpoint(
    "cache-workers",
    partition
) == before

assert cache.get("account:A") == 7000

consume_cache(
    broker,
    cache,
    "cache-workers",
    epoch
)

assert broker.checkpoint(
    "cache-workers",
    partition
) == before + 1
```

The injected failure occurs after successful cache application but before broker acknowledgement.

The inherited CDC receipt handles the replayed batch.

### **14.16 Lab O — Event-store integration**

Use fresh files for this independent laboratory.

```python
from event_store import EventStore
from cdc import Source, Target, import_events
from caching import Cache
from messaging import Broker, consume_cache

events = EventStore("events.db")

events.append(
    "ACCOUNT-X",
    0,
    "command-001",
    [
        ("event-001", "deposit", 10000)
    ]
)

source = Source("event-source.db")
target = Target("event-target.db")

target.bootstrap(source.snapshot())

cache = Cache(
    source,
    target,
    ["A", "B"],
    100,
    30,
    lambda: 0
)

broker = Broker("event-broker.db")

import_events(events, source)

broker.pump(source)

p = broker.route("cdc:" + source.history)
e = broker.claim("cache-workers", p)

consume_cache(
    broker,
    cache,
    "cache-workers",
    e
)

assert cache.get("ACCOUNT-X") == 10000
```

This connects four generations of the actual BankDDS implementation:

```plaintext
v0.10 Event Store
        ↓
v0.11 CDC
        ↓
v0.13 Messaging
        ↓
v0.12 Cache
```

### **14.17 Actual regression results**

All 18 new messaging tests passed.

| Test                    | Verified behavior                                     | Result |
| ----------------------- | ----------------------------------------------------- | ------ |
| `test_append`           | Initial persistent append offset                      | Pass   |
| `test_order`            | Sequential partition offsets                          | Pass   |
| `test_duplicate`        | Identical publication deduplication                   | Pass   |
| `test_conflict`         | Conflicting message identity rejection                | Pass   |
| `test_route`            | Deterministic routing after reopening                 | Pass   |
| `test_topology`         | Incompatible partition count rejection                | Pass   |
| `test_groups`           | Independent consumer-group progress                   | Pass   |
| `test_restart`          | Durable checkpoint and publication identity           | Pass   |
| `test_redelivery`       | Repeated polling before acknowledgement               | Pass   |
| `test_gap`              | Acknowledgement of future offset rejected             | Pass   |
| `test_stale`            | Obsolete ownership epoch rejected                     | Pass   |
| `test_ack_without_poll` | Unpolled message acknowledgement rejected             | Pass   |
| `test_retry_dead`       | Retry threshold and dead-letter advancement           | Pass   |
| `test_forged`           | Modified message acknowledgement rejected             | Pass   |
| `test_pump`             | CDC publication and complete batch consumption        | Pass   |
| `test_cache_redelivery` | Duplicate-safe application after lost acknowledgement | Pass   |
| `test_event_pipeline`   | Actual event-store integration                        | Pass   |
| `test_replay`           | New-group replay                                      | Pass   |

Actual complete regression output:

```plaintext
----------------------------------------------------------------------
Ran 195 tests in 5.191s

OK
```

The standalone laboratory examples above illustrate the implementation. The executed evidence is the regression suite, not a separate execution of every displayed example.

### **14.18 Extended laboratory roadmap**

| Laboratory                                        | Status   |
| ------------------------------------------------- | -------- |
| 18 new messaging regression cases                 | Executed |
| 177 inherited regression cases                    | Executed |
| Persistent database reopening                     | Executed |
| Lost acknowledgement injection                    | Executed |
| CDC/cache integration                             | Executed |
| Event-store integration                           | Executed |
| Concurrent producer stress test                   | Proposed |
| Concurrent consumer fencing test                  | Proposed |
| Abrupt process termination                        | Proposed |
| Broker transaction crash injection                | Proposed |
| CDC publication rollback injection                | Proposed |
| Dead-letter transaction rollback injection        | Proposed |
| Kafka producer idempotence laboratory             | Proposed |
| Kafka transactional processing laboratory         | Proposed |
| Kafka partition rebalancing laboratory            | Proposed |
| RabbitMQ quorum queue failover                    | Proposed |
| Azure Service Bus lock expiration                 | Proposed |
| Native .NET transactional inbox                   | Proposed |
| Network partition and replica failover            | Proposed |
| Financial reconciliation under duplicate delivery | Proposed |

## **15. Production readiness, recovery runbooks and engineering decisions**

### **15.1 Architecture selection matrix**

| Requirement                      | Preferred architectural pattern              |
| -------------------------------- | -------------------------------------------- |
| High-throughput retained events  | Kafka, Pulsar or Event Hubs                  |
| Durable business command queue   | RabbitMQ or Service Bus                      |
| Lightweight service messaging    | NATS JetStream                               |
| Independent replayable consumers | Partitioned retained log                     |
| Complex routing                  | Exchange/topic subscription architecture     |
| Per-account ordering             | Stable account-based routing                 |
| Source transaction preservation  | Complete transaction envelopes               |
| Reliable publication intent      | Transactional outbox                         |
| Multi-writer database capture    | CDC                                          |
| Duplicate-safe local effects     | Transactional inbox                          |
| Cross-service financial workflow | Durable saga or authoritative coordinator    |
| External settlement uncertainty  | Stable identity and outcome inquiry          |
| Poison-message recovery          | Quarantine and controlled replay             |
| Consumer overload                | Backpressure and bounded concurrency         |
| Historical reconstruction        | Retained events plus authoritative snapshots |

### **15.2 Runbook — consumer backlog**

\#chatgpt-mermaid-\_r_c7l\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_c7l\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_c7l\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_c7l\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_c7l\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c7l\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_c7l\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_c7l\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_c7l\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_c7l\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_c7l\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_c7l\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c7l\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c7l\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_c7l\_ p{margin:0;}#chatgpt-mermaid-\_r_c7l\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c7l\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c7l\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c7l\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_c7l\_ .label text,#chatgpt-mermaid-\_r_c7l\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c7l\_ .node rect,#chatgpt-mermaid-\_r_c7l\_ .node circle,#chatgpt-mermaid-\_r_c7l\_ .node ellipse,#chatgpt-mermaid-\_r_c7l\_ .node polygon,#chatgpt-mermaid-\_r_c7l\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_c7l\_ .rough-node .label text,#chatgpt-mermaid-\_r_c7l\_ .node .label text,#chatgpt-mermaid-\_r_c7l\_ .image-shape .label,#chatgpt-mermaid-\_r_c7l\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_c7l\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_c7l\_ .rough-node .label,#chatgpt-mermaid-\_r_c7l\_ .node .label,#chatgpt-mermaid-\_r_c7l\_ .image-shape .label,#chatgpt-mermaid-\_r_c7l\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_c7l\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_c7l\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c7l\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c7l\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_c7l\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_c7l\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_c7l\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c7l\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c7l\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_c7l\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_c7l\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c7l\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c7l\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_c7l\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c7l\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_c7l\_ .icon-shape,#chatgpt-mermaid-\_r_c7l\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_c7l\_ .icon-shape p,#chatgpt-mermaid-\_r_c7l\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_c7l\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_c7l\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c7l\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_c7l\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_c7l\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_c7l\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_c7l\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_c7l\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_c7l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c7l\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_c7l\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_c7l\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_c7l\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c7l\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_c7l\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_c7l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c7l\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_c7l\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_c7l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c7l\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_c7l\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c7l\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_c7l\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_c7l\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_c7l\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_c7l\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_c7l\_ .node rect,#chatgpt-mermaid-\_r_c7l\_ .node circle,#chatgpt-mermaid-\_r_c7l\_ .node ellipse,#chatgpt-mermaid-\_r_c7l\_ .node polygon,#chatgpt-mermaid-\_r_c7l\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_c7l\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_c7l\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_c7l\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_c7l\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c7l\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Consumer lag alertCompare arrival andprocessing ratesConsumer capacity deficit?Inspect partition skewInspect blocked offsetsInspect CPU, network anddatabaseInspect poison messages andretriesRestore safe processingcapacityEstimate backlog recoverytimeMonitor businessreconciliationYesNo

Avoid blindly increasing consumer concurrency. If the authoritative database is already saturated, additional consumers may worsen the incident.

### **15.3 Runbook — broker outage**

| Step | Action                                              |
| ---- | --------------------------------------------------- |
| 1    | Identify affected brokers, partitions and queues    |
| 2    | Verify metadata and replica health                  |
| 3    | Protect producers with bounded buffers and backoff  |
| 4    | Preserve committed outbox or CDC publication intent |
| 5    | Classify uncertain publication outcomes             |
| 6    | Restore broker availability                         |
| 7    | Retry using stable message identities               |
| 8    | Validate consumer ownership and checkpoints         |
| 9    | Drain backlog under controlled capacity             |
| 10   | Reconcile authoritative business outcomes           |

Do not report a payment as failed merely because its notification could not be published.

### **15.4 Runbook — duplicate payment investigation**

Determine whether the duplicate exists at the message, command, ledger-posting or external-settlement layer.

Compare stable identities and authoritative receipts before attempting remediation.

A duplicate broker message may be harmless if the business operation is correctly idempotent. A duplicate ledger posting is a financial incident requiring an authorized correction process.

### **15.5 Runbook — consumer checkpoint corruption**

\#chatgpt-mermaid-\_r_c7m\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_c7m\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_c7m\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_c7m\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_c7m\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c7m\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_c7m\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_c7m\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_c7m\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_c7m\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_c7m\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_c7m\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c7m\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c7m\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_c7m\_ p{margin:0;}#chatgpt-mermaid-\_r_c7m\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c7m\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c7m\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c7m\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_c7m\_ .label text,#chatgpt-mermaid-\_r_c7m\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c7m\_ .node rect,#chatgpt-mermaid-\_r_c7m\_ .node circle,#chatgpt-mermaid-\_r_c7m\_ .node ellipse,#chatgpt-mermaid-\_r_c7m\_ .node polygon,#chatgpt-mermaid-\_r_c7m\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_c7m\_ .rough-node .label text,#chatgpt-mermaid-\_r_c7m\_ .node .label text,#chatgpt-mermaid-\_r_c7m\_ .image-shape .label,#chatgpt-mermaid-\_r_c7m\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_c7m\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_c7m\_ .rough-node .label,#chatgpt-mermaid-\_r_c7m\_ .node .label,#chatgpt-mermaid-\_r_c7m\_ .image-shape .label,#chatgpt-mermaid-\_r_c7m\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_c7m\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_c7m\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c7m\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c7m\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_c7m\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_c7m\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_c7m\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c7m\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c7m\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_c7m\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_c7m\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c7m\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c7m\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_c7m\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_c7m\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_c7m\_ .icon-shape,#chatgpt-mermaid-\_r_c7m\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_c7m\_ .icon-shape p,#chatgpt-mermaid-\_r_c7m\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_c7m\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_c7m\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_c7m\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_c7m\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_c7m\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_c7m\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_c7m\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_c7m\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_c7m\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c7m\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_c7m\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_c7m\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_c7m\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c7m\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_c7m\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_c7m\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c7m\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_c7m\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_c7m\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c7m\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_c7m\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_c7m\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_c7m\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_c7m\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_c7m\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_c7m\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_c7m\_ .node rect,#chatgpt-mermaid-\_r_c7m\_ .node circle,#chatgpt-mermaid-\_r_c7m\_ .node ellipse,#chatgpt-mermaid-\_r_c7m\_ .node polygon,#chatgpt-mermaid-\_r_c7m\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_c7m\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_c7m\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_c7m\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_c7m\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_c7m\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Checkpoint inconsistencydetectedStop affected consumerPreserve current checkpointand evidenceCompare source history andbroker retentionCompare durable businessreceiptsSafe replay boundaryestablished?Replay idempotentlyRebuild from authoritativesnapshotReconcileResume processingYesNo

Checkpoint modification should be treated as a controlled production change, particularly for payment and regulatory workloads.

### **15.6 Runbook — dead-letter queue growth**

Classify failures into transient infrastructure problems, incompatible schemas, invalid business commands and missing dependencies.

Determine whether skipping the affected message is permitted by the business ordering contract.

For ordered CDC streams, repair the failed transaction or reconstruct the target before resuming later transactions.

### **15.7 Runbook — retention exhaustion**

Monitor disk capacity, earliest retained offsets, consumer lag and archive availability.

If required events have already expired, establish a consistent authoritative snapshot and rebuild the affected consumer state.

Do not silently reset financial consumers to the latest available offset.

### **15.8 Runbook — stale consumer ownership**

When an obsolete consumer continues processing after reassignment:

| Boundary               | Required protection                             |
| ---------------------- | ----------------------------------------------- |
| Broker acknowledgement | Group generation or ownership epoch             |
| Broker publication     | Producer identity and epoch where applicable    |
| Database effect        | Idempotency, version checks or resource fencing |
| External settlement    | Stable provider operation identity              |
| Recovery               | Independent authoritative reconciliation        |

Fencing must be enforced at every resource where obsolete authority can cause harm.

### **15.9 Architecture decision records**

Continuing from Lesson 56:

| ADR         | Decision                                                         |
| ----------- | ---------------------------------------------------------------- |
| ADR-DDS-107 | Separate message delivery from business completion               |
| ADR-DDS-108 | Use stable publication identities                                |
| ADR-DDS-109 | Reject conflicting message identity reuse                        |
| ADR-DDS-110 | Use fixed logical messaging partitions                           |
| ADR-DDS-111 | Maintain partition-local append offsets                          |
| ADR-DDS-112 | Persist independent consumer-group checkpoints                   |
| ADR-DDS-113 | Advance only the current acknowledged offset                     |
| ADR-DDS-114 | Fence broker operations using ownership epochs                   |
| ADR-DDS-115 | Persist retry-attempt metadata                                   |
| ADR-DDS-116 | Atomically record dead-letter reference and progress             |
| ADR-DDS-117 | Preserve complete CDC transaction envelopes                      |
| ADR-DDS-118 | Commit publication progress with broker append                   |
| ADR-DDS-119 | Preserve source-history ordering                                 |
| ADR-DDS-120 | Reuse inherited CDC receipts for duplicate application           |
| ADR-DDS-121 | Explicitly separate target commit and broker acknowledgement     |
| ADR-DDS-122 | Model local persistence without claiming distributed replication |

#### **ADR-DDS-110 — Fixed messaging partitions**

**Context:** Changing the partitioning function can move a business ordering domain to a different log.

**Decision:** Persist a fixed partition count and use deterministic SHA-256 modulo routing.

**Consequences:** Routing remains stable across broker reopening.

**Trade-off:** Online partition expansion and migration are unsupported. The inherited database partition map is not reused for messaging ownership.

#### **ADR-DDS-118 — Atomic publication progress**

**Context:** A publisher can fail between message append and publication-checkpoint advancement.

**Decision:** Store both operations in the same SQLite broker transaction.

**Consequences:** The local broker append and its publication cursor share an atomic boundary.

**Trade-off:** This simplifies the educational model but does not represent an external Kafka or RabbitMQ relay's transaction boundary.

#### **ADR-DDS-120 — Duplicate-safe CDC application**

**Context:** The cache consumer may commit its target effect and lose the broker acknowledgement.

**Decision:** Reuse the actual inherited CDC target's durable transaction receipts.

**Consequences:** Identical transaction replay can be recognized without repeating the target mutation.

**Trade-off:** The target must retain its receipts and maintain compatible source history. Arbitrary external side effects remain outside this guarantee.

### **15.10 Risk register**

| Risk ID     | Risk                                   | Severity | Required control                        |
| ----------- | -------------------------------------- | -------- | --------------------------------------- |
| DDS-R057-01 | Duplicate financial posting            | Critical | Business idempotency                    |
| DDS-R057-02 | Lost publication intent                | Critical | Transactional outbox or CDC             |
| DDS-R057-03 | Lost acknowledgement                   | High     | Durable receipts and replay             |
| DDS-R057-04 | Conflicting message identity           | Critical | Payload validation                      |
| DDS-R057-05 | Out-of-order business events           | High     | Explicit ordering domains               |
| DDS-R057-06 | Consumer checkpoint gap                | Critical | Contiguous completion tracking          |
| DDS-R057-07 | Stale consumer authority               | Critical | Resource-level fencing                  |
| DDS-R057-08 | Broker storage exhaustion              | Critical | Capacity and retention controls         |
| DDS-R057-09 | Consumer backlog                       | High     | Capacity and backpressure               |
| DDS-R057-10 | Poison-message blocking                | High     | Controlled repair                       |
| DDS-R057-11 | Retry storm                            | High     | Backoff and jitter                      |
| DDS-R057-12 | Retention gap                          | Critical | Archive or snapshot recovery            |
| DDS-R057-13 | Incompatible message schema            | High     | Compatibility validation                |
| DDS-R057-14 | Unknown settlement outcome             | Critical | Provider identity inquiry               |
| DDS-R057-15 | Source-history divergence              | Critical | History-aware recovery                  |
| DDS-R057-16 | Unauthorized message publication       | Critical | Authentication and authorization        |
| DDS-R057-17 | Sensitive payload exposure             | Critical | Encryption and data governance          |
| DDS-R057-18 | Dead-lettered financial obligation     | Critical | Business reconciliation                 |
| DDS-R057-19 | CDC partition collision                | High     | Dedicated stream or multiplexed routing |
| DDS-R057-20 | Cache interruption after target commit | Critical | Cache disposal and reconstruction       |

### **15.11 Technical debt register**

Continuing from DDS-TD283:

| ID        | Outstanding capability                                  | Priority |
| --------- | ------------------------------------------------------- | -------- |
| DDS-TD284 | Actual network broker transport                         | High     |
| DDS-TD285 | Replicated partition logs                               | Critical |
| DDS-TD286 | Consensus-backed broker metadata                        | Critical |
| DDS-TD287 | Segmented append-log storage                            | High     |
| DDS-TD288 | Sparse offset and time indexes                          | Medium   |
| DDS-TD289 | Time- and size-based retention                          | High     |
| DDS-TD290 | Log compaction and tombstones                           | High     |
| DDS-TD291 | Safe retention-gap recovery                             | Critical |
| DDS-TD292 | Automatic consumer membership                           | High     |
| DDS-TD293 | Heartbeats and ownership leases                         | High     |
| DDS-TD294 | Cooperative partition rebalancing                       | High     |
| DDS-TD295 | Unique delivery-attempt tokens                          | High     |
| DDS-TD296 | Timed retries and exponential backoff                   | High     |
| DDS-TD297 | Dead-letter inspection and replay API                   | High     |
| DDS-TD298 | Topic namespaces and subscriptions                      | High     |
| DDS-TD299 | Online partition migration                              | High     |
| DDS-TD300 | Schema registry and compatibility validation            | High     |
| DDS-TD301 | Producer batching and compression                       | Medium   |
| DDS-TD302 | Bounded producer and consumer buffers                   | High     |
| DDS-TD303 | General transactional inbox implementation              | Critical |
| DDS-TD304 | Authoritative transaction-coordinator messaging adapter | High     |
| DDS-TD305 | External settlement idempotency adapter                 | Critical |
| DDS-TD306 | Broker authentication and authorization                 | Critical |
| DDS-TD307 | Tenant isolation and quotas                             | Critical |
| DDS-TD308 | Concurrent producer and consumer testing                | Critical |
| DDS-TD309 | Abrupt process and power-loss testing                   | Critical |
| DDS-TD310 | Publication rollback fault injection                    | High     |
| DDS-TD311 | Dead-letter rollback fault injection                    | High     |
| DDS-TD312 | Messaging throughput and latency benchmarks             | High     |
| DDS-TD313 | Native Kafka and RabbitMQ adapters                      | High     |
| DDS-TD314 | Azure messaging integration                             | High     |
| DDS-TD315 | Prometheus and OpenTelemetry instrumentation            | High     |
| DDS-TD316 | Automatic cache interruption recovery                   | Critical |
| DDS-TD317 | Independent financial effect reconciliation             | Critical |

Inherited technical debt remains outstanding unless explicitly resolved.

### **15.12 Production readiness checklist**

- Define message and business operation identities.
- Establish authoritative business state ownership.
- Document delivery and ordering guarantees.
- Persist publication intent atomically with business changes.
- Implement duplicate-safe consumer effects.
- Reject conflicting identity reuse.
- Validate message schemas and evolution policies.
- Establish consumer checkpoint recovery.
- Fence obsolete consumers at protected resources.
- Bound producer buffers and consumer concurrency.
- Implement retry backoff and jitter.
- Define poison-message handling by business domain.
- Monitor dead-lettered financial obligations.
- Size broker storage and retention.
- Validate replica failure and failover behavior.
- Monitor message lag and oldest event age.
- Reserve downstream recovery capacity.
- Test lost acknowledgements and unknown outcomes.
- Validate replay against independent financial evidence.
- Enforce authentication, authorization and tenant isolation.
- Protect sensitive message payloads and telemetry.
- Execute concurrency, crash and recovery tests.
- Establish incident response and reconciliation runbooks.

## **16. References, implementation summary and next milestone**

### **16.1 Foundational literature**

| Reference                                                                                     | Engineering contribution                            |
| --------------------------------------------------------------------------------------------- | --------------------------------------------------- |
| Designing Data-Intensive Applications                                                         | Distributed logs, stream processing and consistency |
| Enterprise Integration Patterns                                                               | Messaging architecture and integration patterns     |
| Kafka: a Distributed Messaging System for Log Processing                                      | Original Kafka architecture                         |
| The Log: What every software engineer should know about real-time data's unifying abstraction | Log-oriented system design                          |
| Sagas — Garcia-Molina and Salem                                                               | Long-lived transaction coordination                 |
| Life Beyond Distributed Transactions — Pat Helland                                            | Identity, messaging and distributed business state  |
| In Search of an Understandable Consensus Algorithm                                            | Raft consensus                                      |
| The Tail at Scale                                                                             | Distributed latency and tail amplification          |

### **16.2 Official documentation and source repositories**

| Technology           | Reference                                                                                                                         |
| -------------------- | --------------------------------------------------------------------------------------------------------------------------------- |
| Apache Kafka         | [Official documentation](https://kafka.apache.org/documentation/?utm_source=chatgpt.com)                                          |
| Apache Kafka         | [Source repository](https://github.com/apache/kafka?utm_source=chatgpt.com)                                                       |
| RabbitMQ             | [Official documentation](https://www.rabbitmq.com/docs?utm_source=chatgpt.com)                                                    |
| RabbitMQ             | [Quorum queues](https://www.rabbitmq.com/docs/quorum-queues?utm_source=chatgpt.com)                                               |
| RabbitMQ             | [Publisher confirms and acknowledgements](https://www.rabbitmq.com/docs/confirms?utm_source=chatgpt.com)                          |
| RabbitMQ             | [Source repository](https://github.com/rabbitmq/rabbitmq-server?utm_source=chatgpt.com)                                           |
| Apache Pulsar        | [Official documentation](https://pulsar.apache.org/docs/?utm_source=chatgpt.com)                                                  |
| Apache BookKeeper    | [Official documentation](https://bookkeeper.apache.org/?utm_source=chatgpt.com)                                                   |
| NATS JetStream       | [Documentation](https://docs.nats.io/nats-concepts/jetstream?utm_source=chatgpt.com)                                              |
| Redis Streams        | [Official documentation](https://redis.io/docs/latest/develop/data-types/streams/?utm_source=chatgpt.com)                         |
| Azure Service Bus    | [Microsoft documentation](https://learn.microsoft.com/en-us/azure/service-bus-messaging/?utm_source=chatgpt.com)                  |
| Azure Event Hubs     | [Microsoft documentation](https://learn.microsoft.com/en-us/azure/event-hubs/?utm_source=chatgpt.com)                             |
| AWS SQS              | [Developer guide](https://docs.aws.amazon.com/AWSSimpleQueueService/latest/SQSDeveloperGuide/welcome.html?utm_source=chatgpt.com) |
| AWS SNS              | [Developer guide](https://docs.aws.amazon.com/sns/latest/dg/welcome.html?utm_source=chatgpt.com)                                  |
| Google Cloud Pub/Sub | [Documentation](https://cloud.google.com/pubsub/docs?utm_source=chatgpt.com)                                                      |
| MassTransit          | [Documentation](https://masstransit.io/documentation?utm_source=chatgpt.com)                                                      |
| Confluent .NET       | [Source repository](https://github.com/confluentinc/confluent-kafka-dotnet?utm_source=chatgpt.com)                                |
| Debezium             | [CDC documentation](https://debezium.io/documentation/?utm_source=chatgpt.com)                                                    |
| SQLite               | [Atomic commit internals](https://www.sqlite.org/atomiccommit.html?utm_source=chatgpt.com)                                        |
| OpenTelemetry        | [Messaging semantic conventions](https://opentelemetry.io/docs/specs/semconv/messaging/?utm_source=chatgpt.com)                   |

These are reference entry points. Their current contents, release-specific defaults, cloud service limits and feature availability were not live-verified during this lesson.

### **16.3 Actual implementation verification**

| Verification                   | Actual result  |
| ------------------------------ | -------------- |
| BankDDS v0.12 archive accessed | Successful     |
| Inherited baseline regression  | 177 passed     |
| Baseline runtime               | 2.262 seconds  |
| Inherited files preserved      | 48 of 48       |
| New implementation             | `messaging.py` |
| New regression tests           | 18 passed      |
| Complete regression suite      | 195 passed     |
| Complete runtime               | 5.191 seconds  |
| Persistent broker reopening    | Passed         |
| Publication deduplication      | Passed         |
| Consumer ownership fencing     | Passed         |
| Checkpoint gap rejection       | Passed         |
| Retry and dead-letter handling | Passed         |
| CDC publication                | Passed         |
| Cache redelivery integration   | Passed         |
| Event-store integration        | Passed         |
| Final archive                  | 52 files       |
| ZIP integrity                  | Verified       |

### **16.4 Explicit implementation limitations and design choices**

The principal decision was to implement a persistent educational broker using the existing SQLite transaction helper rather than introducing an external messaging dependency.

| Area                 | Limitation                                                        |
| -------------------- | ----------------------------------------------------------------- |
| Distribution         | Logical partitions in one SQLite database                         |
| Replication          | No replicated broker logs                                         |
| Consensus            | Inherited Raft not integrated into broker                         |
| Concurrency          | Trusted sequential adapter execution; no concurrency stress tests |
| Persistence          | Actual SQLite commits, not custom segment storage                 |
| Routing              | Fixed SHA-256 modulo partitioning                                 |
| Topic architecture   | No independent topic namespace                                    |
| Ownership            | Administrative claims, not timed leases                           |
| Acknowledgement      | Current-message and epoch validation, not unique delivery tokens  |
| Retry                | Persistent poll-attempt counts, no scheduler                      |
| Dead-lettering       | Persistent references, no complete replay API                     |
| Retention            | Unlimited retained messages and receipts                          |
| Replay               | New groups start at offset zero                                   |
| CDC bootstrap        | Simple integration requires target initialized at position zero   |
| CDC routing          | Dedicated compatible partition stream required                    |
| Publication progress | Local broker transaction, not external broker coordination        |
| Target effects       | Separate from broker acknowledgement                              |
| Cache recovery       | Interrupted internal application requires cache reconstruction    |
| Financial effects    | No new authoritative ledger or transaction-coordinator adapter    |
| Security             | Trusted callers and payloads                                      |
| Native platforms     | Kafka, RabbitMQ, Azure and C# examples not executed               |
| Fault testing        | No actual abrupt process termination or power loss                |
| Performance          | No production throughput or latency benchmark                     |

All 195 tests passed. That verifies the tested educational behavior, not full production messaging correctness.

### **16.5 Essential engineering principles**

| Principle                                    | Engineering implication                        |
| -------------------------------------------- | ---------------------------------------------- |
| Broker acceptance is not business completion | Track authoritative workflow state             |
| At-least-once delivery can duplicate work    | Implement idempotent effects                   |
| Exactly-once has a boundary                  | Define which resources participate             |
| Message identity is not business identity    | Deduplicate both where necessary               |
| Outbox preserves publication intent          | Expect possible publication retries            |
| Inbox protects local effects                 | Commit receipt and mutation together           |
| Offsets are partition-local                  | Do not infer global order                      |
| Acknowledge only completed work              | Preserve contiguous progress                   |
| Consumer ownership can change                | Fence obsolete operations                      |
| Broker fencing is not database fencing       | Protect external resources separately          |
| Retention determines replay availability     | Engineer reconstruction procedures             |
| Backlogs require surplus capacity            | Model recovery during ongoing arrivals         |
| Dead-lettering is not business resolution    | Reconcile outstanding obligations              |
| Aggregate conservation is insufficient       | Validate operation-level correctness           |
| Financial truth remains authoritative        | Never substitute broker state for ledger state |

### **16.6 BankDDS implementation evolution**

0551101652200.10.20.30.40.50.60.70.80.90.100.110.120.13

| Version | Lesson | Capability                               |
| ------- | ------ | ---------------------------------------- |
| v0.1    | 45     | Distributed communication simulator      |
| v0.2    | 46     | Distributed consistency models           |
| v0.3    | 47     | Educational Raft consensus               |
| v0.4    | 48     | Committed-state replication              |
| v0.5    | 49     | Persistent transaction coordination      |
| v0.6    | 50     | Partitioning and sharding                |
| v0.7    | 51     | Distributed query optimizer              |
| v0.8    | 52     | Persistent LSM storage                   |
| v0.9    | 53     | Secondary indexing                       |
| v0.10   | 54     | Event sourcing and CQRS                  |
| v0.11   | 55     | Persistent CDC                           |
| v0.12   | 56     | Version-aware caching                    |
| v0.13   | 57     | Persistent messaging broker              |
| v1.0    | 58     | Integrated distributed platform capstone |

### **16.7 Master curriculum progress**

Overall curriculum

# **54.81%**

57 of 104 lessons covered

Phase 04

# **92.86%**

13 of 14 lessons covered

01 — Database Performance Engineering

20/20

02 — Advanced Database Internals Engineering

12/12

03 — Database Reliability Engineering

12/12

04 — Distributed Data Systems & Architecture

13/14

05 — Application & System Performance Engineering

0/16

06 — Cloud Data Platform Engineering

0/10

07 — Financial & Banking Data Engineering

0/12

08 — Advanced Performance Engineering Masterclass

0/8

47 lessons remaining. Coverage represents curriculum progress, not independently assessed mastery.

# **Next lesson — Lesson 58: Distributed Data Platform Capstone**

The final lesson of Phase 04 will integrate the actual thirteen BankDDS development versions into **BankDDS v1.0**.

Unlike the preceding lessons, the primary objective is system integration rather than introducing another isolated distributed-system mechanism.

## **Proposed BankDDS v1.0 architecture**

\#chatgpt-mermaid-\_r_cb2\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(237, 237, 237);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_cb2\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cb2\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_cb2\_ .error-icon{fill:rgb(48, 48, 48);}#chatgpt-mermaid-\_r_cb2\_ .error-text{fill:rgb(237, 237, 237);stroke:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cb2\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_cb2\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_cb2\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_cb2\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_cb2\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_cb2\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_cb2\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cb2\_ .marker.cross{stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cb2\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_cb2\_ p{margin:0;}#chatgpt-mermaid-\_r_cb2\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cb2\_ .cluster-label text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cb2\_ .cluster-label span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cb2\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_cb2\_ .label text,#chatgpt-mermaid-\_r_cb2\_ span{fill:rgb(237, 237, 237);color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cb2\_ .node rect,#chatgpt-mermaid-\_r_cb2\_ .node circle,#chatgpt-mermaid-\_r_cb2\_ .node ellipse,#chatgpt-mermaid-\_r_cb2\_ .node polygon,#chatgpt-mermaid-\_r_cb2\_ .node path{fill:rgb(9, 23, 44);stroke:rgb(31, 78, 148);stroke-width:1px;}#chatgpt-mermaid-\_r_cb2\_ .rough-node .label text,#chatgpt-mermaid-\_r_cb2\_ .node .label text,#chatgpt-mermaid-\_r_cb2\_ .image-shape .label,#chatgpt-mermaid-\_r_cb2\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_cb2\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_cb2\_ .rough-node .label,#chatgpt-mermaid-\_r_cb2\_ .node .label,#chatgpt-mermaid-\_r_cb2\_ .image-shape .label,#chatgpt-mermaid-\_r_cb2\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_cb2\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_cb2\_ .root .anchor path{fill:rgb(175, 175, 175)!important;stroke-width:0;stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cb2\_ .arrowheadPath{fill:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cb2\_ .edgePath .path{stroke:rgb(175, 175, 175);stroke-width:1px;}#chatgpt-mermaid-\_r_cb2\_ .flowchart-link{stroke:rgb(175, 175, 175);fill:none;}#chatgpt-mermaid-\_r_cb2\_ .edgeLabel{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_cb2\_ .edgeLabel p{background-color:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cb2\_ .edgeLabel rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cb2\_ .labelBkg{background-color:rgba(0, 0, 0, 0.5);}#chatgpt-mermaid-\_r_cb2\_ .cluster rect{fill:rgb(48, 48, 48);stroke:rgba(255, 255, 255, 0.15);stroke-width:1px;}#chatgpt-mermaid-\_r_cb2\_ .cluster text{fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cb2\_ .cluster span{color:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cb2\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(48, 48, 48);border:1px solid rgba(255, 255, 255, 0.15);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_cb2\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(237, 237, 237);}#chatgpt-mermaid-\_r_cb2\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_cb2\_ .icon-shape,#chatgpt-mermaid-\_r_cb2\_ .image-shape{background-color:rgb(0, 0, 0);text-align:center;}#chatgpt-mermaid-\_r_cb2\_ .icon-shape p,#chatgpt-mermaid-\_r_cb2\_ .image-shape p{background-color:rgb(0, 0, 0);padding:2px;}#chatgpt-mermaid-\_r_cb2\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_cb2\_ .image-shape .label rect{opacity:0.5;background-color:rgb(0, 0, 0);fill:rgb(0, 0, 0);}#chatgpt-mermaid-\_r_cb2\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_cb2\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_cb2\_ .node .neo-node{stroke:rgb(31, 78, 148);}#chatgpt-mermaid-\_r_cb2\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_cb2\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_cb2\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_cb2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cb2\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_cb2\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_cb2\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_cb2\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cb2\_ [data-look="neo"].node .neo-line path{stroke:rgb(31, 78, 148);filter:none;}#chatgpt-mermaid-\_r_cb2\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_cb2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cb2\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_cb2\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_cb2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cb2\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_cb2\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_cb2\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_cb2\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(153, 206, 255);}#chatgpt-mermaid-\_r_cb2\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_cb2\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_cb2\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-width:1px;}#chatgpt-mermaid-\_r_cb2\_ .node rect,#chatgpt-mermaid-\_r_cb2\_ .node circle,#chatgpt-mermaid-\_r_cb2\_ .node ellipse,#chatgpt-mermaid-\_r_cb2\_ .node polygon,#chatgpt-mermaid-\_r_cb2\_ .node path{fill:rgb(0, 40, 77);stroke:rgba(255, 255, 255, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_cb2\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_cb2\_ .mermaid-decision .label-container{fill:rgb(0, 14, 26);stroke:rgb(26, 62, 95);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_cb2\_ .edgePaths .flowchart-link{stroke:rgb(175, 175, 175);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_cb2\_ .marker{fill:rgb(175, 175, 175);stroke:rgb(175, 175, 175);}#chatgpt-mermaid-\_r_cb2\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Banking API / commandinterfaceFinancial workflowcoordinatorTransaction coordinationAuthoritative event storePartitioned persistentstorageSecondary indexesDistributed query engineCDC sourcePersistent message brokerCQRS projectionCache invalidationFinancial reconciliationVersion-aware cacheNetwork simulatorRaft and replication modelsObservability and recoveryEducational control plane

The capstone must explicitly distinguish genuinely integrated implementation paths from conceptual production architecture. In particular, the existing educational Raft implementation must not be presented as providing durable consensus-backed storage unless that capability is actually implemented and tested.

## **Complete Lesson 58 prompt**

Start Lesson 58 — Distributed Data Platform Capstone.

Complete Phase 04 — Distributed Data Systems & Architecture of our Enterprise Database, Distributed Systems & Performance Engineering Master Curriculum.

Build BankDDS v1.0 from the actual BankDDS v0.13 package, integrating the educational distributed-system implementations developed in Lessons 45–57.

Inspect the actual inherited simulator, consistency models, Raft consensus, replication, transaction coordinator, partition routing, distributed query engine, persistent LSM storage, secondary indexing, event store, CQRS projections, CDC source and target, version-aware cache and persistent messaging broker. Execute the complete inherited regression suite before implementation. Preserve all inherited working files and tests, documenting any necessary compatibility changes.

Include an end-to-end architecture covering authoritative financial state, data plane, control plane, partition ownership, consistency boundaries, transaction coordination, persistent storage, indexing, query execution, event sourcing, CDC, messaging, caching, reconciliation, observability, operational recovery and disaster recovery.

Implement a unified educational BankDDS platform facade with explicit subsystem ownership, persistent configuration, stable source identities, operation identities, deterministic routing, version-aware reads, authoritative mutation boundaries, durable workflow progress, recovery and reconciliation.

Select and clearly document one authoritative financial transaction boundary. Implement a meaningful banking scenario involving account creation, deposits, withdrawals, transfers, duplicate commands, insufficient funds, authoritative balances, transaction history, financial posting evidence and reconciliation. Use integer minor currency units and enforce relevant financial invariants. Do not claim atomicity across separate inherited databases unless actually implemented.

Where feasible, integrate actual event-store operations with CDC publication, persistent messaging, idempotent target consumption, CQRS projections, secondary indexes, distributed query execution and version-aware cache invalidation. Demonstrate the complete data lifecycle from authoritative commit to derived read models.

Integrate the inherited transaction coordinator, partitioning, Raft and replication models where technically valid. Clearly distinguish independent educational simulations from actual persistent platform components. Do not claim durable consensus, distributed serializability, replicated financial durability, atomic cross-database effects or production-grade exactly-once processing without implementation and evidence.

Implement restart and recovery orchestration, stable command deduplication, conflicting identity rejection, duplicate message handling, stale consumer ownership protection, source-history validation, checkpoint reconciliation, cache rebuilding, derived-state reconstruction and independent financial correctness checks.

Investigate inherited technical debt, especially the cache interruption window after target commit, messaging ownership boundaries, CDC publication progress, persistent storage recovery, index consistency and transaction-coordinator partial visibility. Resolve a practical subset and explicitly retain unresolved risks.

Implement meaningful end-to-end regression tests covering authoritative financial mutations, duplicate commands, insufficient funds, persistent restart, source-to-broker publication, message redelivery, lost acknowledgement, CDC target consistency, projection reconstruction, cache invalidation, index and query integration, reconciliation, recovery from interrupted workflows and inherited compatibility.

Execute the complete inherited and new regression suite. Include actual implementation measurements, file preservation verification, package integrity verification and downloadable BankDDS v1.0 source code, documentation and regression evidence.

Include distributed-system mathematics, architecture diagrams, sequence diagrams, consistency and durability matrices, storage and messaging capacity planning, workload modeling, failure-domain analysis, banking scenarios, Python and C# examples, SQL Server, PostgreSQL and MySQL comparisons, Azure reference architecture, source-code investigation, controlled laboratories, operational dashboards, production runbooks, engineering decision matrices, architecture decision records, risk register and technical debt.

Include a comprehensive Phase 04 retrospective connecting Lessons 45–58, a BankDDS v1.0 capability matrix, implemented versus proposed production architecture, remaining correctness limitations, and preparation for Phase 05 — Application & System Performance Engineering.

Build upon the actual MiniDB, BankDBRE and BankDDS learning outcomes without claiming unsupported integration between those projects.

Follow our established 16-section learning standard. Distinguish actual executed tests and measurements from illustrative examples. No knowledge assessment. Maximum 5,000 lines.

Start Lesson 58 — Phase 04 Capstone&#x20;

## **Lesson 57 deliverables**

**BankDDS v0.13 — Complete package**

52 files, including all inherited implementations and the new persistent messaging broker.

**Messaging implementation — messaging.py**

Persistent messages, deduplication, partition offsets, ownership epochs, checkpoints and CDC integration.

**Messaging regression tests — test_messaging.py**

18 new executable regression tests.

**Implementation documentation**

Architecture, execution instructions, assumptions and limitations.

**Complete regression evidence**

195 tests passed in 5.191 seconds — actual execution.

**Lesson 57 completed.** BankDDS v0.13 is ready as the educational baseline for the distributed data platform capstone.

One lesson remains in Phase 04, and 47 lessons remain in the complete master curriculum.
