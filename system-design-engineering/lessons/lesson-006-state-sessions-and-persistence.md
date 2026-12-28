# **Lesson 006 — State, Statelessness, Sessions and Persistence**

# **1. Context and Motivation**

In Lesson 005, we learned how clients and servers communicate through request-response models.

Consider the following sequence of requests in an internet banking application:

```http
POST /api/auth/login
GET  /api/accounts
GET  /api/accounts/1001/balance
POST /api/transfers
GET  /api/transactions
POST /api/auth/logout
```

An important question arises:

**How does the server know that all these requests belong to the same authenticated customer?**

Additional questions follow:

- How does the application remember the customer's preferences?
- How does a shopping cart survive multiple requests?
- How does a bank preserve account balances after a server restart?
- How can another application server continue processing a customer's requests?
- How can a system recover after losing all its in-memory data?
- How does logging out invalidate a previously authenticated session?

All these problems involve **state management**.

## **1.1. What is state?**

State is the information that describes the condition of a system, component, process or business entity at a particular point in time.

For example, a bank account has the following state:

```json
{
  "accountId": "ACC-1001",
  "customerId": "CUS-2001",
  "balance": 10000.00,
  "currency": "SGD",
  "status": "Active",
  "version": 15
}
```

After a successful withdrawal of SGD 500, its state becomes:

```json
{
  "accountId": "ACC-1001",
  "customerId": "CUS-2001",
  "balance": 9500.00,
  "currency": "SGD",
  "status": "Active",
  "version": 16
}
```

The withdrawal causes a **state transition**.

## **1.2. Why state management matters**

State management directly influences the quality attributes we studied in Lesson 004.

| Quality attribute | Influence of state management                          |
| ----------------- | ------------------------------------------------------ |
| Scalability       | Whether additional servers can handle existing users   |
| Availability      | Whether another server can take over after a failure   |
| Durability        | Whether important information survives crashes         |
| Consistency       | Whether components agree on the current state          |
| Performance       | Whether processing requires remote storage access      |
| Security          | Whether authentication and authorization remain valid  |
| Maintainability   | Whether components have clear ownership of information |
| Recoverability    | Whether lost state can be reconstructed                |
| Cost              | How much memory, storage and replication are required  |

State management is one of the foundations of databases, distributed systems, microservices, authentication systems, workflow engines and cloud-native architecture.

# **2. Prerequisites and Learning Objectives**

This lesson builds on:

| Previous lesson | Required foundation                                 |
| --------------- | --------------------------------------------------- |
| Lesson 001      | Systems, inputs, outputs and behavior               |
| Lesson 002      | Components, interfaces, dependencies and boundaries |
| Lesson 003      | Functional requirements and business rules          |
| Lesson 004      | Non-functional requirements and quality attributes  |
| Lesson 005      | Client-server communication and request lifecycle   |

By the end of this lesson, you should understand how to:

- Classify different kinds of system state.
- Design stateful and stateless application architectures.
- Determine where state should live and who should own it.
- Understand cookies, sessions, JWTs and authentication tokens.
- Design distributed session management using Redis.
- Calculate session lifetimes, memory usage and scalability requirements.
- Handle concurrent state modifications.
- Design session invalidation and revocation mechanisms.
- Recover state after application or infrastructure failures.
- Implement state management with C# and ASP.NET Core.
- Evaluate architecture decisions for enterprise banking systems.

# **3. Terminology and Foundations**

## **3.1. State versus data**

Data represents information.

State represents information that determines or describes a system's current condition.

Consider:

| Information                 | Classification                                   |
| --------------------------- | ------------------------------------------------ |
| Customer name               | Data; potentially part of customer entity state  |
| Current account balance     | Business state                                   |
| Historical transfer records | Historical data used to establish business state |
| Current login status        | Authentication state                             |
| Selected language           | Application or preference state                  |
| TCP sequence number         | Connection state                                 |
| Cached exchange rate        | Derived or cached state                          |
| Current workflow step       | Workflow state                                   |

All state is represented using data, but not all stored data necessarily describes the current state.

## **3.2. Types of state**

State can be classified along several independent dimensions. For example, authentication state may be both session-scoped and durable, while business state may exist temporarily in memory before being committed.

### **A. Client state**

State maintained within the client application.

Examples:

- Selected tab.
- Form input.
- Shopping cart draft.
- Browser history.
- Dark mode preference.
- Unsaved document changes.
- Mobile application navigation position.

Common storage locations:

- JavaScript memory.
- Browser cookies.
- Local Storage.
- Session Storage.
- IndexedDB.
- Mobile application storage.

Client-provided state must not automatically be trusted.

For example, a browser may display an account balance, but the banking backend must obtain the authoritative balance from its own trusted systems.

### **B. Connection state**

A network connection contains information needed to maintain communication between endpoints.

A TCP connection maintains state such as:

- Local and remote addresses.
- Local and remote ports.
- Sequence and acknowledgment numbers.
- Send and receive buffers.
- Congestion window.
- Retransmission timers.
- Connection establishment and termination status.

TLS adds cryptographic state, such as traffic keys and record sequence information.

A WebSocket connection may also maintain:

- Connection identifier.
- Subscribed channels.
- Pending messages.
- Heartbeat timestamps.
- Associated user identity.

Connection state usually lives in the operating system, network libraries or application server memory.

It is normally not directly transferable to another application instance when the original connection terminates.

### **C. Request state**

Information required during one request.

In ASP.NET Core:

```csharp
HttpContext
```

It provides access to information such as:

```csharp
HttpContext.Request
HttpContext.Response
HttpContext.User
HttpContext.Items
HttpContext.TraceIdentifier
HttpContext.RequestAborted
```

The lifetime of this state is generally limited to one HTTP request.

A request-scoped dependency may contain:

- Current user identity.
- Database transaction context.
- Correlation identifier.
- Request-specific validation results.

### **D. Session state**

Information maintained across multiple requests belonging to a logical interaction.

Examples:

- Session creation time.
- Last activity time.
- Selected customer account.
- Selected language.
- Temporary form progress.
- Authentication context.
- Device identifier.

A session can outlive any individual HTTP request or TCP connection.

### **E. Application state**

Information maintained by a running application.

Examples:

- Configuration.
- In-memory dictionaries.
- Cached reference data.
- Background worker progress.
- Feature flag snapshots.
- Database connection pools.
- Rate-limiting counters.

Some application state is local to a process, while some may be externalized to shared services.

### **F. Business state**

Information representing the authoritative condition of a business entity or operation.

Examples:

- Account balance.
- Loan application status.
- Customer profile.
- Payment status.
- Ledger entries.
- Approved credit limit.
- Transaction authorization records.

Business state often requires transactional consistency, durability, auditability and explicit ownership.

### **G. Infrastructure state**

Information required by infrastructure components to operate correctly.

Examples:

- Database replication position.
- Distributed lock leases.
- Leader election terms.
- Kafka consumer offsets.
- Kubernetes resource state.
- Recovery checkpoints.
- Cache expiration metadata.

Infrastructure state may be invisible to the end user, but losing it can still cause significant system failures.

## **3.3. Transient versus durable state**

| Property          | Transient state               | Durable state                             |
| ----------------- | ----------------------------- | ----------------------------------------- |
| Lifetime          | Temporary                     | Survives defined failure scenarios        |
| Typical storage   | RAM, ephemeral cache          | Database, persistent log, durable storage |
| Loss tolerance    | Often acceptable              | Usually limited or unacceptable           |
| Examples          | UI selections, response cache | Ledger, committed payments                |
| Recovery approach | Recreate or discard           | Restore or replay                         |
| Typical retention | Seconds to hours              | Days to years                             |

Durability must always be qualified by a failure model.

A file surviving an application restart does not necessarily survive disk corruption, host destruction or a regional disaster.

## **3.4. State across lifetimes**

| Lifetime             | Example                            |
| -------------------- | ---------------------------------- |
| CPU operation        | Register values                    |
| Method invocation    | Local variables                    |
| HTTP request         | Request-scoped services            |
| TCP connection       | Socket buffers                     |
| Application process  | Static fields and in-memory caches |
| User session         | Session context                    |
| Business transaction | Payment execution state            |
| Business entity      | Customer account                   |
| Long-term retention  | Financial audit records            |

These lifetimes are not strictly nested. For example, a user session may span several connections, and one connection may carry requests belonging to different logical sessions over time.

# **4. Mental Models**

## **4.1. Stateful architecture**

A component is stateful with respect to a particular interaction when future processing depends on information retained from previous interactions.

Consider an application instance holding session data in an in-memory dictionary:

```plaintext
Application Server A

Session S1:
    User = Customer100
    SelectedAccount = ACC-1001

Session S2:
    User = Customer200
    SelectedAccount = ACC-2001
```

When a subsequent request arrives, the server uses its existing state to identify the previous interaction.

The outcome depends on the request and the retained state.

## **4.2. Stateless architecture**

A component is stateless with respect to client interactions when it does not require conversational state from previous requests to remain in that component.

Each request contains the context necessary to process it, or a reference that allows the required context to be obtained from an external source.

```http
GET /api/accounts/1001/balance
Authorization: Bearer <access-token>
```

Any appropriately configured application instance can process the request.

However:

> Stateless application servers do not imply a stateless business system.

The application still reads persistent account information from a database.

## **4.3. Comparing three common architectures**

Local stateShared stateSelf-contained token

**Stateful application instance:** A different server cannot access the session unless you provide replication or another state-sharing mechanism.

## **4.4. Stateless does not mean memoryless**

A stateless application server can still contain:

- Database connection pools.
- Thread pools.
- TCP connections.
- Temporary variables.
- Local caches.
- Configuration.
- Cryptographic verification keys.

The important distinction is whether losing that particular server destroys information required to continue the logical user interaction.

A useful architecture test is:

> If any application instance were terminated immediately, could the next request be handled correctly by another healthy instance?

This property is sometimes described as having interchangeable or fungible application instances.

## **4.5. State ownership**

Every important state item should have a clearly defined authoritative owner.

| State                   | Authoritative owner                    | Other representations           |
| ----------------------- | -------------------------------------- | ------------------------------- |
| Customer identity       | Identity service                       | Token claims                    |
| Account balance         | Core banking ledger or account service | Read model, cache               |
| Payment status          | Payment service                        | Dashboard projection            |
| Authentication session  | Identity/session service               | Session identifier              |
| Reporting totals        | Reporting pipeline                     | Dashboard cache                 |
| Connection subscription | Connection-management service          | Distributed connection registry |

A cache may contain a copy of the account balance, but it must not independently decide what the account balance becomes.

# **5. Mathematics and Formal Definitions**

## **5.1. Mathematical representation of state**

Let:

- \\(S_t\\) represent system state at time \\(t\\).
- \\(I_t\\) represent an input or event.
- \\(O_t\\) represent an output.
- \\(F\\) represent the state transition function.
- \\(G\\) represent the output function.

A stateful system can be represented as:

\\[ S\_{t+1}=F(S_t,I_t) \\]

\\[ O_t=G(S_t,I_t) \\]

The next state depends on both the current state and the input.

For a strictly stateless deterministic function:

\\[ O_t=G(I_t) \\]

The output depends only on the supplied input.

In a real stateless application tier, external state may also influence the output:

\\[ O_t=G(I_t,D_t,C_t) \\]

Where:

- \\(D_t\\): external database state.
- \\(C_t\\): external context, such as authentication claims or configuration.

The application instance does not need to retain previous client-specific state locally.

## **5.2. State vector**

A complete system state can be represented as a collection of state variables:

\\[ S_t=(s_1,s_2,s_3,\ldots,s_n) \\]

For an authenticated banking session:

\\[ S_t=(U,A,R,T_c,T_a,V) \\]

Where:

| Variable  | Meaning                   |
| --------- | ------------------------- |
| \\(U\\)   | User identifier           |
| \\(A\\)   | Authentication status     |
| \\(R\\)   | Session revocation status |
| \\(T_c\\) | Creation timestamp        |
| \\(T_a\\) | Last activity timestamp   |
| \\(V\\)   | State version             |

An authenticated session is therefore more than a single Boolean value representing whether a customer is logged in.

## **5.3. Finite state machines**

A finite state machine can be represented by:

\\[ M=(Q,\Sigma,\delta,q_0,F) \\]

Where:

- \\(Q\\): possible states.
- \\(\Sigma\\): input events.
- \\(\delta\\): transition function.
- \\(q_0\\): initial state.
- \\(F\\): terminal or accepting states, depending on the model.

For a simplified bank transfer:

\\[ Q=\\{Created,Validated,Authorized,Posted,Rejected\\} \\]

Example transitions:

| Current state | Event                  | Next state |
| ------------- | ---------------------- | ---------- |
| Created       | Validation succeeds    | Validated  |
| Created       | Validation fails       | Rejected   |
| Validated     | Authorization succeeds | Authorized |
| Validated     | Authorization fails    | Rejected   |
| Authorized    | Ledger commit succeeds | Posted     |

A transition directly from `Created` to `Posted` should be prohibited if it bypasses mandatory validation and authorization.

## **5.4. Session expiration mathematics**

A production session may have both:

- An idle timeout.
- An absolute timeout.

Let:

- \\(T_c\\): creation time.
- \\(T_a\\): last accepted activity time.
- \\(D_i\\): allowed inactivity duration.
- \\(D_a\\): absolute maximum duration.

Then:

\\[ E_i=T_a+D_i \\]

\\[ E_a=T_c+D_a \\]

The effective expiration is:

\\[ \boxed{E=\min(E_i,E_a)} \\]

At current time \\(t\\), the remaining lifetime is:

\\[ TTL(t)=\max(0,E-t) \\]

A session is usable only when:

\\[ Valid(t)=Exists \land \neg Revoked \land (t\<E) \\]

Other conditions, such as account status, credential version and required authentication strength, may also apply.

### **Interactive session expiration model**

**Idle timeout**

15 min

**Absolute timeout**

60 min

Last accepted activity

40 min

Current time since login

45 min

Effective expiration

# **55 min**

Remaining TTL

# **10 min**

Session active

The next accepted activity can extend the idle deadline but cannot extend the absolute deadline.

Model assumes the session exists, is not revoked, and the specified last activity was previously accepted.

Suppose a user logs in at 09:00.

The session uses:

- Idle timeout: 15 minutes.
- Absolute timeout: 60 minutes.

At 09:10, the user makes another accepted request.

The new effective expiration becomes:

\\[ \min(09{:}10+15m,\\;10{:}00)=09{:}25 \\]

At 09:55, assuming uninterrupted valid activity:

\\[ \min(09{:}55+15m,\\;10{:}00)=10{:}00 \\]

An idle timeout alone is insufficient because continuous activity can otherwise keep a session alive indefinitely.

## **5.5. Session identifier entropy**

A session identifier must be unpredictable.

Let a cryptographically random identifier contain \\(b\\) bits of entropy.

The number of possible identifiers is:

\\[ N=2^b \\]

For 128 bits:

\\[ N=2^{128}\approx3.4\times10^{38} \\]

For \\(n\\) randomly generated identifiers, the approximate probability of at least one collision is:

\\[ P\_{\text{collision}} \approx\frac{n(n-1)}{2^{b+1}} \\]

For one billion generated 128-bit identifiers:

\\[ P\_{\text{collision}}\approx1.47\times10^{-21} \\]

This assumes independent, uniformly random identifier generation.

Collision resistance is only one requirement. Session identifiers must also resist guessing, theft, unintended disclosure and replay.

## **5.6. State reconstruction**

Suppose the current business state is obtained by applying a sequence of events to an initial state.

\\[ S_n=F(F(\ldots F(S_0,e_1),e_2)\ldots,e_n) \\]

For a bank account:

\\[ B_n=B_0+\sum Credits-\sum Debits \\]

Example:

| Event           | Amount     | Balance    |
| --------------- | ---------- | ---------- |
| Opening balance | SGD 10,000 | SGD 10,000 |
| Deposit         | +2,000     | 12,000     |
| Withdrawal      | −500       | 11,500     |
| Transfer        | −1,500     | 10,000     |

If the stored balance projection is lost, the system may reconstruct it from authoritative ledger entries.

This introduces the foundations of event sourcing, write-ahead logging, recovery and materialized views, which we will study more deeply in later lessons.

# **6. Internal Architecture**

## **6.1. Process memory**

A simplified application process contains several memory regions.

Consider a C# service:

```csharp
public class SessionManager
{
    private readonly Dictionary<string, string> _sessions = new();
}
```

All sessions exist in the application's managed heap.

If the application process is terminated, the dictionary disappears.

Even registering this class as a singleton does not make its data durable or shared across multiple application instances.

## **6.2. Memory and persistent storage hierarchy**

| Storage mechanism      | Scope            | Survives application restart?            | Shared across instances?       |
| ---------------------- | ---------------- | ---------------------------------------- | ------------------------------ |
| Local variable         | Invocation       | No                                       | No                             |
| C# static field        | Process          | No                                       | No                             |
| `ConcurrentDictionary` | Process          | No                                       | No                             |
| `IMemoryCache`         | Process          | No                                       | No                             |
| Browser cookie         | Client           | Depends on browser behavior              | Presented to different servers |
| Local persistent file  | Host/volume      | Usually                                  | Not automatically              |
| Redis                  | External service | Usually, if only the app restarts        | Yes                            |
| Relational database    | External service | Yes, subject to durability configuration | Yes                            |
| Durable event log      | External service | Yes, subject to configuration            | Yes                            |

An external Redis service may survive an application crash while still losing data during its own failure. These are different failure boundaries.

## **6.3. Connection state versus session state**

The terms connection and session are frequently confused.

A user may:

- Log in through one TCP connection.
- Close that connection.
- Establish another connection.
- Continue accessing the application using the same authentication session.

HTTP is stateless at the protocol semantics level, while TCP itself is connection-oriented and stateful.

HTTP cookies, authentication headers and external application stores introduce stateful behavior above HTTP's request-response semantics.

## **6.4. Cookies**

A cookie is a name-value item maintained by a browser and sent with eligible HTTP requests.

A server can create a cookie using the `Set-Cookie` response header.

```http
HTTP/1.1 200 OK
Set-Cookie: __Host-bank_session=opaque_random_id; Path=/; Secure; HttpOnly; SameSite=Lax
```

On subsequent eligible requests, the browser sends:

```http
GET /api/accounts HTTP/1.1
Host: banking.example.com
Cookie: __Host-bank_session=opaque_random_id
```

The cookie may carry an opaque session identifier, a protected authentication ticket or other application data.

A cookie is a transport and storage mechanism, not inherently an authentication session.

### **Important cookie attributes**

| Attribute  | Purpose                                                       |
| ---------- | ------------------------------------------------------------- |
| `Secure`   | Restricts transmission to secure contexts under browser rules |
| `HttpOnly` | Prevents ordinary JavaScript access to the cookie             |
| `SameSite` | Influences delivery on cross-site requests                    |
| `Path`     | Controls path-based delivery                                  |
| `Domain`   | Controls which hosts may receive the cookie                   |
| `Expires`  | Defines an expiration date                                    |
| `Max-Age`  | Defines a lifetime in seconds                                 |

For a `__Host-` prefixed cookie, use `Secure`, `Path=/` and no `Domain` attribute.

Security considerations:

- `HttpOnly` reduces direct JavaScript theft but does not prevent injected scripts from performing authenticated actions.
- `SameSite` reduces some CSRF risks but is not a complete substitute for anti-forgery protection.
- Cookie expiration and server-side session expiration are independent.
- Closing a browser is not a reliable server-side logout mechanism.

## **6.5. Server-side sessions**

Server-side sessions use a small identifier in the client and maintain the associated information externally.

```plaintext
Browser:

    session_id = "a7f2c9..."

Session Store:

    a7f2c9... →
    {
        userId: "CUS-100",
        createdAt: "...",
        lastActivity: "...",
        authenticationLevel: "MFA",
        revoked: false
    }
```

The internal request flow is:

Session StoreIdentity ServiceApplication ServerBrowserSession StoreIdentity ServiceApplication ServerBrowser#chatgpt-mermaid-\_r_7bm\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7bm\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7bm\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7bm\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_7bm\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7bm\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7bm\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7bm\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7bm\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7bm\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7bm\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7bm\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7bm\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7bm\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7bm\_ p{margin:0;}#chatgpt-mermaid-\_r_7bm\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_7bm\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7bm\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7bm\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_7bm\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7bm\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_7bm\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_7bm\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_7bm\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_7bm\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_7bm\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_7bm\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_7bm\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_7bm\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_7bm\_ .labelText,#chatgpt-mermaid-\_r_7bm\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_7bm\_ .loopText,#chatgpt-mermaid-\_r_7bm\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_7bm\_ .sectionTitle,#chatgpt-mermaid-\_r_7bm\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_7bm\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_7bm\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_7bm\_ .noteText,#chatgpt-mermaid-\_r_7bm\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_7bm\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_7bm\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_7bm\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_7bm\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_7bm\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_7bm\_ .actor-man circle,#chatgpt-mermaid-\_r_7bm\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_7bm\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_7bm\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_7bm\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7bm\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7bm\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7bm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7bm\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7bm\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7bm\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7bm\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7bm\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_7bm\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7bm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7bm\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7bm\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7bm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7bm\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7bm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7bm\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Submit authentication requestAuthenticate userAuthentication resultCreate session with expirySession storedSet-Cookie with opaque IDNext request + cookieLookup and validate sessionSession contextAuthorized response

Advantages:

- Centralized control.
- Straightforward session invalidation.
- Small client-side identifier.
- Sensitive session details remain server-side.

Disadvantages:

- Additional storage dependency.
- Network lookup latency.
- Session store capacity requirements.
- Replication and failover complexity.

## **6.6. Client-side sessions**

A client-side session carries some or all of its session information within a cryptographically protected client-held representation.

A server can validate the protected information without loading a complete session record on every request.

Examples:

- Protected authentication cookies.
- Signed session payloads.
- Encrypted authentication tickets.
- Self-contained JWT access tokens.

Advantages:

- Fewer session-store lookups.
- Easier application-tier scaling.
- Independent request processing.

Disadvantages:

- Revocation becomes more complicated.
- Larger request headers.
- Claims can become stale.
- Cryptographic key management is required.
- Replay protection requires additional design.

Never treat an unsigned client-provided JSON object as a trustworthy authentication session.

## **6.7. JWT fundamentals**

A JSON Web Token is a standardized representation of claims. JWTs may be cryptographically signed, encrypted or both, depending on the selected representation and security design.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.rfc-editor.org\&sz=32)

rfc-editor.org+1



A commonly used signed JWT uses the compact JWS representation:

```plaintext
BASE64URL(header).
BASE64URL(payload).
BASE64URL(signature)
```

Example decoded header:

```json
{
  "alg": "RS256",
  "typ": "JWT",
  "kid": "signing-key-01"
}
```

Example decoded payload:

```json
{
  "iss": "https://identity.example.com",
  "sub": "CUS-1001",
  "aud": "banking-api",
  "iat": 1760000000,
  "nbf": 1760000000,
  "exp": 1760000300,
  "jti": "token-identifier",
  "scope": "accounts.read"
}
```

| Claim | Meaning                  |
| ----- | ------------------------ |
| `iss` | Issuer                   |
| `sub` | Subject                  |
| `aud` | Intended audience        |
| `iat` | Issued-at timestamp      |
| `nbf` | Earliest valid timestamp |
| `exp` | Expiration timestamp     |
| `jti` | Token identifier         |

For an HMAC-based signed JWT, the conceptual signing operation is:

\\[ Signature=HMAC\_{SHA256}(K,H+"."+P) \\]

Where:

- \\(K\\): secret signing key.
- \\(H\\): Base64URL-encoded header.
- \\(P\\): Base64URL-encoded payload.

With an asymmetric algorithm such as RS256:

- The issuer signs using its private key.
- Resource servers verify using the corresponding trusted public key.

A signature provides authenticity and integrity; it does not provide confidentiality.

Base64URL is also not encryption. Anyone holding an ordinary signed JWT can decode its payload.

Consequently, avoid putting sensitive financial details, passwords or unnecessary personal information inside token claims.

### **JWT validation requirements**

A resource server should validate at least:

1. The cryptographic signature.
2. The allowed signing algorithm.
3. The trusted issuer.
4. The intended audience.
5. Expiration.
6. Not-before constraints when present.
7. The expected token type and applicable authorization policy.

The token must not be trusted simply because its contents can be decoded.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.rfc-editor.org\&sz=32)

rfc-editor.org



## **6.8. Access tokens, refresh tokens and ID tokens**

These concepts serve different purposes.

| Token              | Primary purpose                                          | Intended recipient        |
| ------------------ | -------------------------------------------------------- | ------------------------- |
| Access token       | Authorize API access                                     | Resource server           |
| Refresh token      | Obtain replacement access tokens                         | Authorization server      |
| ID token           | Communicate authentication information in OpenID Connect | Client application        |
| Session identifier | Reference a server-side session                          | Session-aware application |

Access tokens are often short-lived. Refresh tokens typically have a longer controlled lifetime and require stronger storage and lifecycle protection.

Neither access tokens nor refresh tokens are required to use JWT as their format.

### **Token lifecycle**

Resource APIAuthorization ServerClientResource APIAuthorization ServerClient#chatgpt-mermaid-\_r_7cj\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7cj\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7cj\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7cj\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_7cj\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7cj\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7cj\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7cj\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7cj\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7cj\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7cj\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7cj\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7cj\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7cj\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7cj\_ p{margin:0;}#chatgpt-mermaid-\_r_7cj\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_7cj\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7cj\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7cj\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_7cj\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7cj\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_7cj\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_7cj\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_7cj\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_7cj\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_7cj\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_7cj\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_7cj\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_7cj\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_7cj\_ .labelText,#chatgpt-mermaid-\_r_7cj\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_7cj\_ .loopText,#chatgpt-mermaid-\_r_7cj\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_7cj\_ .sectionTitle,#chatgpt-mermaid-\_r_7cj\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_7cj\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_7cj\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_7cj\_ .noteText,#chatgpt-mermaid-\_r_7cj\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_7cj\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_7cj\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_7cj\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_7cj\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_7cj\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_7cj\_ .actor-man circle,#chatgpt-mermaid-\_r_7cj\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_7cj\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_7cj\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_7cj\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7cj\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7cj\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7cj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7cj\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7cj\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7cj\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7cj\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7cj\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_7cj\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7cj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7cj\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7cj\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7cj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7cj\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7cj\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7cj\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Access token expiresComplete authorization code flowAccess token + refresh tokenRequest with access tokenProtected resourceRefresh token grantNew access token + rotated refresh tokenRequest with new access tokenProtected resource

OAuth 2.0 concerns delegated authorization. OpenID Connect extends OAuth with an authentication layer.

Modern OAuth security guidance calls for refresh-token rotation or sender-constraining for public clients. Refresh-token rotation allows the authorization server to detect reuse of a previously consumed token.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.rfc-editor.org\&sz=32)

rfc-editor.org



# **7. Algorithms and Execution Flows**

## **7.1. Session creation**

A secure session creation flow involves more than assigning a user ID.

```plaintext
1. Receive authentication result.
2. Verify authentication succeeded.
3. Generate a cryptographically random identifier.
4. Create a session record.
5. Record creation and last-activity timestamps.
6. Define absolute and idle expiration.
7. Bind the session to the authenticated identity.
8. Store the session atomically.
9. Issue the session cookie or identifier.
10. Return the response.
```

Session record example:

```json
{
  "sessionIdHash": "hash-of-random-session-id",
  "userId": "CUS-1001",
  "createdAt": 1760000000,
  "lastActivityAt": 1760000000,
  "absoluteExpiresAt": 1760003600,
  "authenticationLevel": "MFA",
  "credentialVersion": 12,
  "version": 1
}
```

For opaque random tokens, storing a cryptographic hash rather than the raw token can reduce the impact of some session-store disclosure scenarios.

## **7.2. Session validation algorithm**

```plaintext
ValidateSession(sessionId, currentTime):

    If sessionId is missing:
        Return Unauthenticated

    session = LoadSession(sessionId)

    If session does not exist:
        Return Unauthenticated

    If session is revoked:
        Return Unauthenticated

    If currentTime >= session.absoluteExpiresAt:
        Return Expired

    If currentTime >= session.lastActivityAt + idleTimeout:
        Return Expired

    If credential version is no longer valid:
        Return ReauthenticationRequired

    If account is disabled:
        Return AccessDenied

    Update accepted activity atomically

    Return AuthenticatedSession
```

The lookup, expiration check and activity update should be designed to avoid races with concurrent logout or invalidation.

## **7.3. Session sliding expiration**

Without sliding expiration:

```plaintext
Login at 09:00
Expiration at 09:15

Request at 09:10
Expiration remains 09:15
```

With sliding expiration:

```plaintext
Login at 09:00
Expiration at 09:15

Request at 09:10
Expiration extends to 09:25

Request at 09:20
Expiration extends to 09:35
```

With an absolute maximum of 09:30, the final effective deadline is capped at 09:30.

Not every request should necessarily extend a banking session.

Examples of activity that might not count:

- Background polling.
- Static asset requests.
- Automatic health checks.
- Unauthenticated requests.
- Automated network heartbeats.

Define accepted activity according to the business and security requirements.

## **7.4. Session invalidation**

Session invalidation makes an existing session unusable before or at its natural expiration.

Typical causes:

| Event                        | Expected action                               |
| ---------------------------- | --------------------------------------------- |
| User logs out                | Revoke the session                            |
| Password reset               | Revoke affected sessions according to policy  |
| Account disabled             | Deny further authenticated activity           |
| Session expired              | Reject the session                            |
| Suspicious activity          | Revoke or require step-up authentication      |
| Refresh token reuse detected | Revoke affected token family                  |
| Privilege change             | Re-evaluate or invalidate authorization state |

Deleting a browser cookie alone does not invalidate a stolen copy of that cookie.

A complete logout design should revoke the corresponding server-side session or otherwise enforce the intended token revocation policy, then remove the client-side credential.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://cheatsheetseries.owasp.org\&sz=32)

OWASP Cheat Sheet Series



## **7.5. Refresh-token rotation algorithm**

Assume that refresh token \\(R_1\\) is active.

```plaintext
Receive R1

Atomically:
    Verify R1 is active
    Mark R1 as consumed
    Create R2
    Store R2 in same token family

Return:
    New access token
    R2
```

A subsequent unauthorized reuse of \\(R_1\\) indicates possible replay.

\#chatgpt-mermaid-\_r_7dr\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7dr\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7dr\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7dr\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_7dr\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7dr\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7dr\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7dr\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7dr\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7dr\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7dr\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7dr\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7dr\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7dr\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7dr\_ p{margin:0;}#chatgpt-mermaid-\_r_7dr\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7dr\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7dr\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7dr\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_7dr\_ .label text,#chatgpt-mermaid-\_r_7dr\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7dr\_ .node rect,#chatgpt-mermaid-\_r_7dr\_ .node circle,#chatgpt-mermaid-\_r_7dr\_ .node ellipse,#chatgpt-mermaid-\_r_7dr\_ .node polygon,#chatgpt-mermaid-\_r_7dr\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_7dr\_ .rough-node .label text,#chatgpt-mermaid-\_r_7dr\_ .node .label text,#chatgpt-mermaid-\_r_7dr\_ .image-shape .label,#chatgpt-mermaid-\_r_7dr\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_7dr\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_7dr\_ .rough-node .label,#chatgpt-mermaid-\_r_7dr\_ .node .label,#chatgpt-mermaid-\_r_7dr\_ .image-shape .label,#chatgpt-mermaid-\_r_7dr\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_7dr\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_7dr\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7dr\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7dr\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_7dr\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_7dr\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_7dr\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_7dr\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_7dr\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_7dr\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_7dr\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7dr\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7dr\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_7dr\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7dr\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_7dr\_ .icon-shape,#chatgpt-mermaid-\_r_7dr\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_7dr\_ .icon-shape p,#chatgpt-mermaid-\_r_7dr\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_7dr\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_7dr\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_7dr\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_7dr\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_7dr\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_7dr\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7dr\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7dr\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7dr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7dr\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7dr\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7dr\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7dr\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7dr\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_7dr\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7dr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7dr\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7dr\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7dr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7dr\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7dr\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7dr\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_7dr\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_7dr\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_7dr\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_7dr\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_7dr\_ .node rect,#chatgpt-mermaid-\_r_7dr\_ .node circle,#chatgpt-mermaid-\_r_7dr\_ .node ellipse,#chatgpt-mermaid-\_r_7dr\_ .node polygon,#chatgpt-mermaid-\_r_7dr\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_7dr\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_7dr\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_7dr\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_7dr\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7dr\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Receive refresh tokenToken active?Atomically consume oldtokenIssue replacement tokenReturn new credentialsDetect possible replayRevoke affected token familyRequire reauthenticationYesPreviously consumedUnknown or expired

Concurrent legitimate refresh requests can also trigger reuse behavior. Production systems should design client-side refresh coordination and carefully defined server-side handling rather than blindly issuing multiple successors.

## **7.6. State update algorithms**

Consider two concurrent requests modifying a session counter.

Initial state:

```plaintext
counter = 10
version = 5
```

Request A reads `10`.

Request B also reads `10`.

Both independently calculate `11`.

```plaintext
Request A writes 11.
Request B writes 11.
Final value = 11.
Expected value = 12.
```

This is a lost-update anomaly.

Three common solutions are:

### **Pessimistic locking**

```plaintext
Acquire lock
Read current state
Modify state
Write state
Release lock
```

### **Optimistic concurrency control**

```plaintext
Read state and version
Calculate new state

Update only if version still matches

If update fails:
    Reload and resolve conflict
```

Mathematically:

\\[ Update(S_v)\text{ succeeds iff }V\_{current}=v \\]

### **Atomic operations**

For operations such as counters, use a storage-level atomic primitive:

```redis
INCR session:counter
```

Never assume that a thread-safe dictionary automatically makes a sequence of separate read-modify-write operations atomic.

# **8. Internal Architecture Diagrams**

## **8.1. Stateful application servers with sticky sessions**

\#chatgpt-mermaid-\_r_7em\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7em\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7em\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7em\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_7em\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7em\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7em\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7em\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7em\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7em\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7em\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7em\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7em\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7em\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7em\_ p{margin:0;}#chatgpt-mermaid-\_r_7em\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7em\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7em\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7em\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_7em\_ .label text,#chatgpt-mermaid-\_r_7em\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7em\_ .node rect,#chatgpt-mermaid-\_r_7em\_ .node circle,#chatgpt-mermaid-\_r_7em\_ .node ellipse,#chatgpt-mermaid-\_r_7em\_ .node polygon,#chatgpt-mermaid-\_r_7em\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_7em\_ .rough-node .label text,#chatgpt-mermaid-\_r_7em\_ .node .label text,#chatgpt-mermaid-\_r_7em\_ .image-shape .label,#chatgpt-mermaid-\_r_7em\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_7em\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_7em\_ .rough-node .label,#chatgpt-mermaid-\_r_7em\_ .node .label,#chatgpt-mermaid-\_r_7em\_ .image-shape .label,#chatgpt-mermaid-\_r_7em\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_7em\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_7em\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7em\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7em\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_7em\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_7em\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_7em\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_7em\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_7em\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_7em\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_7em\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7em\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7em\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_7em\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7em\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_7em\_ .icon-shape,#chatgpt-mermaid-\_r_7em\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_7em\_ .icon-shape p,#chatgpt-mermaid-\_r_7em\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_7em\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_7em\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_7em\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_7em\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_7em\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_7em\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7em\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7em\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7em\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7em\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7em\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7em\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7em\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7em\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_7em\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7em\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7em\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7em\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7em\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7em\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7em\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7em\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_7em\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_7em\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_7em\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_7em\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_7em\_ .node rect,#chatgpt-mermaid-\_r_7em\_ .node circle,#chatgpt-mermaid-\_r_7em\_ .node ellipse,#chatgpt-mermaid-\_r_7em\_ .node polygon,#chatgpt-mermaid-\_r_7em\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_7em\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_7em\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_7em\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_7em\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7em\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Customer ALoad BalancerCustomer BApplication AApplication BLocal Sessions ALocal Sessions BBusiness DatabaseAffinity AAffinity B

A load balancer maintains or calculates routing affinity so that requests belonging to one user are usually routed to the same backend instance.

Affinity methods include:

- Load-balancer cookies.
- Source IP hashing.
- Application session identifiers.
- Consistent hashing.
- Connection-level routing.

Session affinity and sticky sessions are closely related terms.

However, a sticky connection is not necessarily the same as a sticky application session.

### **Problems with sticky sessions**

- Server failures can destroy sessions.
- Popular users may cause uneven load.
- Autoscaling does not immediately redistribute existing sessions.
- Rolling deployments can disrupt users.
- Source IP affinity may perform poorly when many users share NAT infrastructure.

Affinity is a routing solution, not a durability mechanism.

## **8.2. Stateless application servers with Redis sessions**

\#chatgpt-mermaid-\_r_7en\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7en\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7en\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7en\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_7en\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7en\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7en\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7en\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7en\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7en\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7en\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7en\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7en\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7en\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7en\_ p{margin:0;}#chatgpt-mermaid-\_r_7en\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7en\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7en\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7en\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_7en\_ .label text,#chatgpt-mermaid-\_r_7en\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7en\_ .node rect,#chatgpt-mermaid-\_r_7en\_ .node circle,#chatgpt-mermaid-\_r_7en\_ .node ellipse,#chatgpt-mermaid-\_r_7en\_ .node polygon,#chatgpt-mermaid-\_r_7en\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_7en\_ .rough-node .label text,#chatgpt-mermaid-\_r_7en\_ .node .label text,#chatgpt-mermaid-\_r_7en\_ .image-shape .label,#chatgpt-mermaid-\_r_7en\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_7en\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_7en\_ .rough-node .label,#chatgpt-mermaid-\_r_7en\_ .node .label,#chatgpt-mermaid-\_r_7en\_ .image-shape .label,#chatgpt-mermaid-\_r_7en\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_7en\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_7en\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7en\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7en\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_7en\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_7en\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_7en\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_7en\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_7en\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_7en\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_7en\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7en\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7en\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_7en\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7en\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_7en\_ .icon-shape,#chatgpt-mermaid-\_r_7en\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_7en\_ .icon-shape p,#chatgpt-mermaid-\_r_7en\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_7en\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_7en\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_7en\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_7en\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_7en\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_7en\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7en\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7en\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7en\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7en\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7en\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7en\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7en\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7en\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_7en\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7en\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7en\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7en\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7en\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7en\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7en\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7en\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_7en\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_7en\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_7en\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_7en\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_7en\_ .node rect,#chatgpt-mermaid-\_r_7en\_ .node circle,#chatgpt-mermaid-\_r_7en\_ .node ellipse,#chatgpt-mermaid-\_r_7en\_ .node polygon,#chatgpt-mermaid-\_r_7en\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_7en\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_7en\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_7en\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_7en\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7en\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Client with Session CookieLoad Balancer.NET Instance 1.NET Instance 2.NET Instance 3Redis SessionsBusiness DatabaseRedis Replica

Each application instance can retrieve the session from Redis.

Application instances can generally be replaced independently.

But Redis becomes a shared dependency, and its failures must be included in the architecture.

## **8.3. Distributed Redis session replication**

Redis ReplicaRedis PrimaryApp ServerRedis ReplicaRedis PrimaryApp Server#chatgpt-mermaid-\_r_7eu\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7eu\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7eu\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7eu\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_7eu\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7eu\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7eu\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7eu\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7eu\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7eu\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7eu\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7eu\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7eu\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7eu\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7eu\_ p{margin:0;}#chatgpt-mermaid-\_r_7eu\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_7eu\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7eu\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7eu\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_7eu\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7eu\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_7eu\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_7eu\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_7eu\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_7eu\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_7eu\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_7eu\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_7eu\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_7eu\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_7eu\_ .labelText,#chatgpt-mermaid-\_r_7eu\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_7eu\_ .loopText,#chatgpt-mermaid-\_r_7eu\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_7eu\_ .sectionTitle,#chatgpt-mermaid-\_r_7eu\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_7eu\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_7eu\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_7eu\_ .noteText,#chatgpt-mermaid-\_r_7eu\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_7eu\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_7eu\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_7eu\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_7eu\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_7eu\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_7eu\_ .actor-man circle,#chatgpt-mermaid-\_r_7eu\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_7eu\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_7eu\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_7eu\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7eu\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7eu\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7eu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7eu\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7eu\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7eu\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7eu\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7eu\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_7eu\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7eu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7eu\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7eu\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7eu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7eu\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7eu\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7eu\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Store session S1Apply write in memoryAcknowledgmentReplicate write asynchronouslyApply session S1Replication acknowledgment

The primary can acknowledge a write before the replica has received or processed it.

If the primary fails during that interval, the write may be lost.

Redis replication is normally asynchronous. `WAIT` can reduce exposure to lost replicated writes but does not by itself provide a strongly consistent failover guarantee.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://redis.io\&sz=32)

Docs



This matters especially for session revocation.

If a recently revoked session is present on a stale promoted replica, additional safeguards are needed to prevent it from becoming usable again.

## **8.4. Connection state management in a banking notification service**

\#chatgpt-mermaid-\_r_7f3\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7f3\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7f3\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7f3\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_7f3\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7f3\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7f3\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7f3\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7f3\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7f3\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7f3\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7f3\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7f3\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7f3\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7f3\_ p{margin:0;}#chatgpt-mermaid-\_r_7f3\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7f3\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7f3\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7f3\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_7f3\_ .label text,#chatgpt-mermaid-\_r_7f3\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7f3\_ .node rect,#chatgpt-mermaid-\_r_7f3\_ .node circle,#chatgpt-mermaid-\_r_7f3\_ .node ellipse,#chatgpt-mermaid-\_r_7f3\_ .node polygon,#chatgpt-mermaid-\_r_7f3\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_7f3\_ .rough-node .label text,#chatgpt-mermaid-\_r_7f3\_ .node .label text,#chatgpt-mermaid-\_r_7f3\_ .image-shape .label,#chatgpt-mermaid-\_r_7f3\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_7f3\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_7f3\_ .rough-node .label,#chatgpt-mermaid-\_r_7f3\_ .node .label,#chatgpt-mermaid-\_r_7f3\_ .image-shape .label,#chatgpt-mermaid-\_r_7f3\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_7f3\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_7f3\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7f3\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7f3\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_7f3\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_7f3\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_7f3\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_7f3\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_7f3\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_7f3\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_7f3\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7f3\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7f3\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_7f3\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7f3\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_7f3\_ .icon-shape,#chatgpt-mermaid-\_r_7f3\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_7f3\_ .icon-shape p,#chatgpt-mermaid-\_r_7f3\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_7f3\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_7f3\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_7f3\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_7f3\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_7f3\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_7f3\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7f3\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7f3\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7f3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7f3\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7f3\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7f3\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7f3\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7f3\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_7f3\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7f3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7f3\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7f3\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7f3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7f3\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7f3\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7f3\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_7f3\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_7f3\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_7f3\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_7f3\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_7f3\_ .node rect,#chatgpt-mermaid-\_r_7f3\_ .node circle,#chatgpt-mermaid-\_r_7f3\_ .node ellipse,#chatgpt-mermaid-\_r_7f3\_ .node polygon,#chatgpt-mermaid-\_r_7f3\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_7f3\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_7f3\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_7f3\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_7f3\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7f3\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Mobile Client AWebSocket Node 1Mobile Client BWebSocket Node 2Connection RegistryPayment ServiceMessage Broker

A distributed connection registry might store:

```plaintext
User CUS-100:
    Node = WebSocket-01
    ConnectionId = CONN-991
    LastHeartbeat = ...
```

However, the real socket still belongs to WebSocket Node 1.

If Node 1 crashes:

1. The socket is lost.
2. The client reconnects.
3. Authentication is validated.
4. A new connection identifier is assigned.
5. Subscriptions are reconstructed.
6. Missed notifications may be replayed using a durable cursor.

The registry is not a substitute for the actual socket.

## **8.5. Durable state recovery architecture**

\#chatgpt-mermaid-\_r_7fk\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7fk\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7fk\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7fk\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_7fk\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7fk\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7fk\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7fk\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7fk\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7fk\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7fk\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7fk\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7fk\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7fk\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7fk\_ p{margin:0;}#chatgpt-mermaid-\_r_7fk\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7fk\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7fk\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7fk\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_7fk\_ .label text,#chatgpt-mermaid-\_r_7fk\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7fk\_ .node rect,#chatgpt-mermaid-\_r_7fk\_ .node circle,#chatgpt-mermaid-\_r_7fk\_ .node ellipse,#chatgpt-mermaid-\_r_7fk\_ .node polygon,#chatgpt-mermaid-\_r_7fk\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_7fk\_ .rough-node .label text,#chatgpt-mermaid-\_r_7fk\_ .node .label text,#chatgpt-mermaid-\_r_7fk\_ .image-shape .label,#chatgpt-mermaid-\_r_7fk\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_7fk\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_7fk\_ .rough-node .label,#chatgpt-mermaid-\_r_7fk\_ .node .label,#chatgpt-mermaid-\_r_7fk\_ .image-shape .label,#chatgpt-mermaid-\_r_7fk\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_7fk\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_7fk\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7fk\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7fk\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_7fk\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_7fk\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_7fk\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_7fk\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_7fk\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_7fk\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_7fk\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7fk\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7fk\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_7fk\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7fk\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_7fk\_ .icon-shape,#chatgpt-mermaid-\_r_7fk\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_7fk\_ .icon-shape p,#chatgpt-mermaid-\_r_7fk\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_7fk\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_7fk\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_7fk\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_7fk\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_7fk\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_7fk\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7fk\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7fk\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7fk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7fk\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7fk\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7fk\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7fk\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7fk\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_7fk\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7fk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7fk\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7fk\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7fk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7fk\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7fk\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7fk\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_7fk\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_7fk\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_7fk\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_7fk\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_7fk\_ .node rect,#chatgpt-mermaid-\_r_7fk\_ .node circle,#chatgpt-mermaid-\_r_7fk\_ .node ellipse,#chatgpt-mermaid-\_r_7fk\_ .node polygon,#chatgpt-mermaid-\_r_7fk\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_7fk\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_7fk\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_7fk\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_7fk\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7fk\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Business CommandBusiness ServiceDatabase TransactionDurable Ledger or Event LogCurrent State ProjectionCheckpointRecovery Process

The fundamental recovery principle is:

\\[ RecoveredState=Snapshot+\text{ordered replay of later committed changes} \\]

A recovery process must also identify duplicate records, incomplete transactions and changes that must not be applied twice.

# **9. Worked Calculations**

## **9.1. Distributed session memory capacity**

Suppose an internet banking platform has:

| Parameter                              | Value     |
| -------------------------------------- | --------- |
| Concurrent retained sessions           | 1,000,000 |
| Average serialized session payload     | 2 KiB     |
| Estimated per-session storage overhead | 300 bytes |
| Number of copies                       | 2         |
| Target memory utilization              | 70%       |

First calculate the estimated size of one session:

\\[ B_s=2048+300=2348\text{ bytes} \\]

Total memory required for one copy:

\\[ M_p=1,000,000\times2348 \\]

\\[ M_p\approx2.19\text{ GiB} \\]

With one primary and one replica:

\\[ M\_{total}=2\times2.19=4.38\text{ GiB} \\]

Required provisioned memory at a 70% target:

\\[ M\_{provisioned}=\frac{4.38}{0.7} \approx6.25\text{ GiB} \\]

Approximately 3.12 GiB per node, before additional operational memory requirements.

### **Interactive session capacity calculator**

Retained sessions

1,000,000

Payload per session

2 KiB

Number of copies

123

Target utilization

70%

Primary dataset

# **2.19 GiB**

All copies

# **4.37 GiB**

Total estimated provisioned memory

# **6.25 GiB**

Includes an illustrative 300 bytes of overhead per session. Real Redis memory must be measured, including fragmentation, replication buffers, clients and persistence-related overhead.

## **9.2. Session population using Little's Law**

Little's Law states:

\\[ L=\lambda W \\]

Where:

- \\(L\\): average number of sessions retained.
- \\(\lambda\\): average session creation rate.
- \\(W\\): average retained session lifetime.

Suppose:

- Login rate: 200 sessions per second.
- Average retained lifetime: 25 minutes.

Convert minutes to seconds:

\\[ W=25\times60=1500s \\]

Therefore:

\\[ L=200\times1500=300,000 \\]

The expected average retained population is 300,000 sessions under stable conditions.

This is not necessarily the number of simultaneously active users. Idle sessions may remain in storage until expiration.

## **9.3. Network bandwidth**

Suppose:

- 20,000 application requests per second.
- Average session payload: 2 KiB.
- One session read per request.

Then:

\\[ B=20,000\times2048 \\]

\\[ B=40,960,000\text{ bytes/s} \\]

Approximately:

\\[ 39.06\text{ MiB/s} \\]

Or:

\\[ 327.68\text{ Mbit/s} \\]

This excludes protocol overhead, request keys, TLS, responses unrelated to session data and replication traffic.

If every request also writes the full 2 KiB session back, the combined application-session-store payload traffic approximately doubles.

This is one reason to avoid storing large objects in user sessions.

## **9.4. Authentication header overhead**

Consider two possible credential sizes:

- Opaque identifier: 43 bytes.
- Signed JWT: 1,200 bytes.

At 20,000 requests per second:

\\[ \Delta B=20,000(1200-43) \\]

\\[ \Delta B=23,140,000\text{ bytes/s} \\]

Approximately 23.14 MB/s of additional uncompressed credential bytes.

HTTP header compression, connection reuse, cookie attributes and actual token sizes can change this result.

The architectural lesson is that removing a remote session lookup does not necessarily eliminate all performance costs. It may relocate the cost to networking and cryptographic verification.

## **9.5. Latency decomposition**

For a request that reads a remote session:

\\[ T\_{request}=T\_{network}+T\_{queue}+T\_{auth} +T\_{session}+T\_{business}+T\_{serialization} \\]

Example:

| Component                   | Latency   |
| --------------------------- | --------- |
| Client and proxy network    | 15 ms     |
| Application queue           | 3 ms      |
| Authentication processing   | 1 ms      |
| Redis session access        | 2 ms      |
| Business database operation | 20 ms     |
| Business logic              | 4 ms      |
| Serialization               | 5 ms      |
| **Total**                   | **50 ms** |

0 ms6 ms12 ms18 ms24 msNetworkQueueAuthenticationSession storeDatabaseBusiness logicSerialization

Optimizing the 2 ms session lookup alone cannot significantly improve a request dominated by database and network time.

Also, summing the individual components' P99 latency values does not generally produce the end-to-end P99. Percentiles must be measured or modeled using the joint distribution of request durations.

## **9.6. Availability impact of external session storage**

Assume a simplified request path requires:

- Application tier: 99.99% availability.
- Session tier: 99.9% availability.
- Database tier: 99.99% availability.

If their availability is independent:

\\[ A\_{system}=A\_{app}\times A\_{session}\times A\_{db} \\]

\\[ A\_{system}=0.9999\times0.999\times0.9999 \\]

\\[ A\_{system}\approx99.8800\\% \\]

Equivalent average downtime over 30 days:

\\[ D=(1-A\_{system})\times30\times24\times60 \\]

\\[ D\approx51.83\text{ minutes} \\]

Real systems may have correlated failures, redundancy, retries and different dependencies per operation.

Nevertheless, this calculation demonstrates that externalizing state improves application replaceability but may add a critical availability dependency.

# **10. Architectural Alternatives and Trade-offs**

## **10.1. Session architecture comparison**

| Architecture                            | Horizontal scaling         | Revocation                              | Main weakness                        |
| --------------------------------------- | -------------------------- | --------------------------------------- | ------------------------------------ |
| Local memory sessions                   | Difficult without affinity | Local                                   | Session loss on node failure         |
| Sticky sessions                         | Moderate                   | Local or coordinated                    | Node dependency and uneven routing   |
| Replicated application sessions         | Moderate                   | Requires coordination                   | Replication complexity               |
| Redis-backed sessions                   | Good                       | Centralized                             | Shared Redis dependency              |
| SQL-backed sessions                     | Good                       | Centralized                             | Database load and latency            |
| Protected client-side cookies           | Good                       | Requires additional controls            | Stale or replayed credentials        |
| Self-contained JWT                      | Good                       | Requires expiry or revocation mechanism | Stale claims                         |
| Opaque access tokens with introspection | Good                       | Centralized                             | Introspection latency and dependency |
| Hybrid token/session architecture       | Good                       | Flexible                                | Additional components and complexity |

## **10.2. Stateful application server versus stateless application server**

| Consideration             | Stateful                     | Stateless application tier           |
| ------------------------- | ---------------------------- | ------------------------------------ |
| Local request processing  | Potentially faster           | May need external lookups            |
| Rolling deployment        | More difficult               | Usually easier                       |
| Automatic scaling         | Requires state-aware routing | Easier request distribution          |
| Server replacement        | May lose state               | Generally interchangeable            |
| Infrastructure complexity | Initially lower              | External state services required     |
| Failure blast radius      | Often node-local             | Shared storage can affect many users |
| State ownership           | May be unclear               | More explicit                        |

A stateless architecture is often appropriate for general-purpose HTTP API workers.

However, inherently stateful workloads also exist:

- Databases.
- Stateful stream processors.
- Multiplayer simulation servers.
- WebSocket connection managers.
- Distributed coordinators.
- Workflow execution engines.

The objective is not to remove state everywhere. It is to place state within the correct component and failure boundary.

## **10.3. Cookies versus JWT**

Comparing cookies with JWT directly can be misleading.

A cookie answers:

> How does the browser store and transmit a value?

JWT answers:

> How is a set of claims represented and cryptographically protected?

Possible combinations include:

| Storage/transport    | Credential representation       |
| -------------------- | ------------------------------- |
| Cookie               | Opaque session ID               |
| Cookie               | Protected authentication ticket |
| Cookie               | JWT                             |
| Authorization header | JWT                             |
| Authorization header | Opaque access token             |

For browser-based banking applications, a backend-for-frontend (BFF) architecture is one useful option.

```plaintext
Browser
    |
    | Secure, HttpOnly session cookie
    v
Backend-for-Frontend
    |
    | Access token
    v
Banking APIs
```

Access and refresh tokens can remain server-side within the BFF, reducing direct exposure to frontend JavaScript.

This pattern introduces its own session storage, CSRF protection and operational requirements.

## **10.4. State partitioning versus replication**

Partitioning and replication solve different problems.

**Partitioning** distributes different subsets of state across storage nodes.

```plaintext
Partition 1: Sessions A–F
Partition 2: Sessions G–M
Partition 3: Sessions N–Z
```

**Replication** stores additional copies of the same state.

```plaintext
Partition 1 Primary: Sessions A–F
Partition 1 Replica: Sessions A–F
```

Partitioning increases total capacity. Replication can improve resilience and, in some architectures, read scalability.

The alphabetic ranges above are conceptual; practical session stores commonly partition using hashes.

# **11. Performance and Capacity Engineering**

## **11.1. Session store operation amplification**

Suppose every authenticated request requires:

1. Read the session.
2. Update its last activity and expiration.
3. Check an external credential version.

At 20,000 authenticated requests per second, the resulting operations are:

| Operation                | Operations/second |
| ------------------------ | ----------------- |
| Session read             | 20,000            |
| Session touch            | 20,000            |
| Credential version check | 20,000            |
| **Total**                | **60,000**        |

Define session operation amplification:

\\[ A_s=\frac{\text{Session-related storage operations}} {\text{Application requests}} \\]

For this design:

\\[ A_s=3 \\]

A workload with 20,000 application RPS therefore does not necessarily mean only 20,000 infrastructure operations per second.

### **Optimization techniques**

- Retrieve multiple needed fields together.
- Use atomic server-side scripts where appropriate.
- Avoid redundant lookups within one request.
- Update last activity at a bounded frequency.
- Avoid storing entire business objects in sessions.
- Use carefully designed caching for low-risk authorization information.
- Reuse Redis connections.

A touch coalescing interval of 30 seconds can substantially reduce writes for active users, but it also introduces activity-recording imprecision. The timeout policy must account for that deliberately.

## **11.2. Horizontal application scalability**

Assume incoming traffic:

\\[ \lambda=20,000\text{ requests/s} \\]

One instance can handle:

\\[ C=4,000\text{ requests/s} \\]

At a target of 70% capacity:

\\[ C\_{target}=4,000\times0.7=2,800 \\]

Minimum application instance count:

\\[ N=\left\lceil\frac{20,000}{2,800}\right\rceil \\]

\\[ N=8 \\]

For an additional one-instance failure tolerance while preserving that target:

\\[ N\_{N+1}=9 \\]

This assumes evenly distributed load and no shared bottleneck.

Scaling the nine application servers will not help if the session store is already saturated.

A simplified end-to-end throughput limit is:

\\[ X\_{max}\leq \min(C\_{application},C\_{session},C\_{database}) \\]

For the session tier:

\\[ C\_{session,requests}\approx \frac{C\_{session,operations}}{A_s} \\]

## **11.3. Affinity and load skew**

Consider six servers receiving 12,000 requests per second.

With uniform routing:

\\[ \lambda_i=\frac{12,000}{6}=2,000 \\]

With sticky sessions, the load distribution may become uneven.

Uniform routing

Illustrative sticky routing

01.5K3K4.5KABCDEF

Both distributions total 12,000 RPS.

However, Server A receives 4,200 RPS under the skewed distribution.

If its maximum capacity is 3,500 RPS, it is overloaded even though the system has unused capacity elsewhere.

Sticky routing can therefore reduce the effective utilization of total application capacity.

## **11.4. Local versus remote state access**

The following values are illustrative orders of magnitude, not guaranteed benchmarks.

| Operation                           | Possible latency scale                   |
| ----------------------------------- | ---------------------------------------- |
| CPU cache access                    | Nanoseconds                              |
| Main memory access                  | Tens to hundreds of nanoseconds          |
| Managed in-memory dictionary lookup | Nanoseconds to microseconds or more      |
| Remote Redis lookup                 | Sub-millisecond to several milliseconds  |
| Relational database query           | Milliseconds and potentially much higher |
| Cross-region session lookup         | Often tens to hundreds of milliseconds   |

Actual performance depends on hardware, contention, payload, serialization, network, connection reuse and deployment topology.

## **11.5. Tail latency and state dependencies**

Even if most session accesses are fast, occasional slow operations can damage end-to-end response times.

0 ms10 ms20 ms30 ms40 msP50P90P95P99P99.9

For high-throughput banking systems, monitor:

- P50, P95, P99 and P99.9 where useful.
- Timeouts.
- Connection pool or multiplexer pressure.
- CPU usage.
- Memory usage.
- Network bandwidth.
- Evicted keys.
- Expired keys.
- Replication lag.
- Session validation failures.
- Cache hit/miss ratios.
- Hot keys or heavily active sessions.

# **12. Correctness and Invariants**

## **12.1. State invariants**

An invariant is a condition that must remain true across valid system states or transitions.

For a session:

\\[ CreatedAt\leq LastActivityAt \\]

\\[ EffectiveExpiry\leq AbsoluteExpiry \\]

\\[ Revoked\Rightarrow \neg Valid \\]

For a banking transfer:

- A posted transfer must have the required ledger entries.
- The same idempotency key must not produce duplicate transfers within its defined scope.
- The debit and credit must satisfy applicable accounting rules.

For a simplified same-currency, zero-fee transfer between two accounts:

\\[ A\_{before}+B\_{before} = A\_{after}+B\_{after} \\]

This conservation invariant applies to that simplified closed transfer model, not to every possible banking workflow involving fees, FX or external settlement.

## **12.2. Session state machine**

\#chatgpt-mermaid-\_r_7hm\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7hm\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7hm\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7hm\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_7hm\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7hm\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7hm\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7hm\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7hm\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7hm\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7hm\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7hm\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7hm\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7hm\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7hm\_ p{margin:0;}#chatgpt-mermaid-\_r_7hm\_ defs [id$="-barbEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7hm\_ g.stateGroup text{fill:rgb(83, 154, 248);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_7hm\_ g.stateGroup text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_7hm\_ g.stateGroup .state-title{font-weight:bolder;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7hm\_ g.stateGroup rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_7hm\_ g.stateGroup line{stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_7hm\_ .transition{stroke:rgb(143, 143, 143);stroke-width:1;fill:none;}#chatgpt-mermaid-\_r_7hm\_ .stateGroup .composit{fill:transparent;border-bottom:1px;}#chatgpt-mermaid-\_r_7hm\_ .stateGroup .alt-composit{fill:#e0e0e0;border-bottom:1px;}#chatgpt-mermaid-\_r_7hm\_ .state-note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_7hm\_ .state-note text{fill:rgb(13, 13, 13);stroke:none;font-size:10px;}#chatgpt-mermaid-\_r_7hm\_ .stateLabel .box{stroke:none;stroke-width:0;fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_7hm\_ .edgeLabel .label rect{fill:rgb(222, 234, 251);opacity:0.5;}#chatgpt-mermaid-\_r_7hm\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_7hm\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_7hm\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_7hm\_ .edgeLabel .label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7hm\_ .label div .edgeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7hm\_ .stateLabel text{fill:rgb(13, 13, 13);font-size:10px;font-weight:bold;}#chatgpt-mermaid-\_r_7hm\_ .node circle.state-start{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7hm\_ .node .fork-join{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7hm\_ .node circle.state-end{fill:rgb(83, 154, 248);stroke:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_7hm\_ .end-state-inner{fill:transparent;stroke-width:1.5;}#chatgpt-mermaid-\_r_7hm\_ .node rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_7hm\_ .node polygon{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_7hm\_ [id$="-barbEnd"]{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7hm\_ .statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_7hm\_ .cluster-label,#chatgpt-mermaid-\_r_7hm\_ .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7hm\_ .statediagram-cluster rect.outer{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_7hm\_ .statediagram-state .divider{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_7hm\_ .statediagram-state .title-state{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_7hm\_ .statediagram-cluster.statediagram-cluster .inner{fill:transparent;}#chatgpt-mermaid-\_r_7hm\_ .statediagram-cluster.statediagram-cluster-alt .inner{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_7hm\_ .statediagram-cluster .inner{rx:0;ry:0;}#chatgpt-mermaid-\_r_7hm\_ .statediagram-state rect.basic{rx:5px;ry:5px;}#chatgpt-mermaid-\_r_7hm\_ .statediagram-state rect.divider{stroke-dasharray:10,10;fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_7hm\_ .note-edge{stroke-dasharray:5;}#chatgpt-mermaid-\_r_7hm\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_7hm\_ .statediagram-note rect{fill:rgb(243, 243, 243);stroke:rgb(107, 198, 127);stroke-width:1px;rx:0;ry:0;}#chatgpt-mermaid-\_r_7hm\_ .statediagram-note text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7hm\_ .statediagram-note .nodeLabel{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7hm\_ .statediagram .edgeLabel{color:red;}#chatgpt-mermaid-\_r_7hm\_ [id$="-dependencyStart"],#chatgpt-mermaid-\_r_7hm\_ [id$="-dependencyEnd"]{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);stroke-width:1;}#chatgpt-mermaid-\_r_7hm\_ .statediagramTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7hm\_ [data-look="neo"].statediagram-cluster rect{fill:rgb(222, 234, 251);stroke:url(#chatgpt-mermaid-\_r_7hm\_-gradient);stroke-width:1;}#chatgpt-mermaid-\_r_7hm\_ [data-look="neo"].statediagram-cluster rect.outer{rx:5px;ry:5px;filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7hm\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_7hm\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7hm\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7hm\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7hm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7hm\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7hm\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7hm\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7hm\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7hm\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_7hm\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7hm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7hm\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7hm\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7hm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7hm\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7hm\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7hm\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}ActiveStepUpRequiredExpiredRevokedSuccessful authenticationAccepted activityRisk or sensitive actionAdditional authenticationsucceedsTimeout reachedTimeout reachedLogout or security actionSecurity action

Expired and revoked sessions are terminal for that logical session.

Reauthentication creates a new authenticated session rather than reviving an invalid credential.

## **12.3. Session consistency models**

Different state types require different consistency guarantees.

### **Stronger consistency**

Appropriate when state changes affect critical security or business behavior.

Examples:

- Session revocation.
- Credential version changes.
- Account freeze.
- Payment authorization.
- Ledger commits.

### **Eventual consistency**

Often acceptable for information that can be temporarily stale.

Examples:

- User language preference.
- Recently viewed accounts.
- Non-critical dashboard layout.
- Notification unread count.

### **Read-your-writes consistency**

After a user modifies state, their next request should observe their own successful modification.

For example:

```plaintext
Request A changes preferred language to English.
Request B retrieves preference.
Expected: English.
```

If Request B reads from a lagging replica, it may receive the previous preference.

## **12.4. Logout versus concurrent requests**

A particularly important race condition occurs when logout and an authenticated request execute concurrently.

Logout RequestSession StoreRequest ALogout RequestSession StoreRequest A#chatgpt-mermaid-\_r_7i1\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7i1\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7i1\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7i1\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_7i1\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7i1\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7i1\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7i1\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7i1\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7i1\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7i1\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7i1\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7i1\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7i1\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7i1\_ p{margin:0;}#chatgpt-mermaid-\_r_7i1\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_7i1\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7i1\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7i1\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_7i1\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7i1\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_7i1\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_7i1\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_7i1\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_7i1\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_7i1\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_7i1\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_7i1\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_7i1\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_7i1\_ .labelText,#chatgpt-mermaid-\_r_7i1\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_7i1\_ .loopText,#chatgpt-mermaid-\_r_7i1\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_7i1\_ .sectionTitle,#chatgpt-mermaid-\_r_7i1\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_7i1\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_7i1\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_7i1\_ .noteText,#chatgpt-mermaid-\_r_7i1\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_7i1\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_7i1\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_7i1\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_7i1\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_7i1\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_7i1\_ .actor-man circle,#chatgpt-mermaid-\_r_7i1\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_7i1\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_7i1\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_7i1\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7i1\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7i1\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7i1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7i1\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7i1\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7i1\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7i1\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7i1\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_7i1\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7i1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7i1\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7i1\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7i1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7i1\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7i1\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7i1\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Validate sessionActiveRevoke sessionRevocation committedLogout completedContinues processing based on earlier validation

The session was active when Request A validated it.

Does logout guarantee that Request A cannot commit any further action?

Not automatically.

The architecture must define the meaning of revocation:

- Reject requests that begin validation after revocation.
- Cancel known in-progress requests when possible.
- Revalidate authorization before sensitive operations.
- Enforce version checks or fencing at the relevant business commit boundary when stronger guarantees are required.

A session-store lookup and a banking database commit are separate operations. A second lookup alone reduces the race window but does not eliminate it.

## **12.5. Session state must not substitute for business authorization**

Consider:

```json
{
  "userId": "CUS-1001",
  "isAuthenticated": true
}
```

This does not establish that the customer owns `ACC-9999`.

A valid authorization decision requires additional checks.

\\[ Authorized= Authenticated \land Permission \land ResourceAccess \land BusinessPolicy \\]

For a payment, the business policy may include:

- Account ownership.
- Account status.
- Payment limits.
- Required authentication level.
- Fraud and risk decisions.
- Current authorization rules.

Session authenticity and business authorization are separate concerns.

# **13. Failures, Reliability and Security**

## **13.1. Failure-mode analysis**

| Failure                          | Potential outcome                  | Engineering response                                            |
| -------------------------------- | ---------------------------------- | --------------------------------------------------------------- |
| Application process crashes      | Local state disappears             | Externalize or reconstruct required state                       |
| Server is redeployed             | Existing users lose local sessions | Shared storage and compatible schemas                           |
| Redis unavailable                | Session lookup fails               | Fail closed for protected operations                            |
| Redis primary fails              | Recent state updates may be lost   | Replication and explicit recovery policy                        |
| Replica returns stale state      | Revoked session appears active     | Stronger revocation authority or validation                     |
| Session key evicted              | Customer unexpectedly logged out   | Capacity isolation and eviction policy                          |
| Browser cookie deleted           | Client loses session reference     | Reauthenticate                                                  |
| Session token stolen             | Unauthorized session replay        | TLS, credential protection, revocation                          |
| Signing key compromised          | Forged authentication tokens       | Emergency key rotation and trust revocation                     |
| Clock skew                       | Premature or delayed expiration    | Clock monitoring and bounded skew policy                        |
| Concurrent session updates       | Lost changes                       | Atomic updates or optimistic concurrency                        |
| Restored session backup is stale | Old session becomes usable         | Invalidate restored sessions or verify durable revocation state |

## **13.2. Fail-open versus fail-closed**

Assume a banking request requires session validation, but Redis times out.

### **Fail-open**

```plaintext
Session status cannot be verified.
Allow the request anyway.
```

This can create an authentication bypass and is generally inappropriate for protected banking operations.

### **Fail-closed**

```plaintext
Session status cannot be verified.
Do not allow the protected operation.
```

For an actual invalid session, the API may return:

```http
HTTP/1.1 401 Unauthorized
```

For a temporary dependency failure, a `503 Service Unavailable` response may be more accurate:

```http
HTTP/1.1 503 Service Unavailable
```

This avoids falsely telling the client that a valid session has necessarily expired.

A request that is authenticated but lacks permission normally receives:

```http
HTTP/1.1 403 Forbidden
```

Some systems deliberately use `404 Not Found` in specific resource authorization scenarios to avoid disclosing resource existence.

## **13.3. Session fixation**

Session fixation occurs when an existing session identifier becomes associated with an authenticated user without appropriate identifier renewal.

A secure authentication lifecycle creates or rotates the session credential when authentication or a significant privilege transition occurs.

Conceptual flow:

```plaintext
Anonymous interaction
        ↓
Successful authentication
        ↓
Generate new authenticated session identifier
        ↓
Invalidate previous authentication context
```

Avoid simply converting a client-selected identifier into a trusted authenticated session.

## **13.4. Session hijacking**

Session hijacking involves unauthorized use of a valid session credential.

Mitigations include:

- TLS.
- Cryptographically random identifiers.
- Secure cookie configuration.
- Short, risk-based timeouts.
- Server-side revocation.
- Contextual risk analysis.
- Session renewal.
- Reauthentication for sensitive operations.
- Avoiding credentials in URLs, logs or telemetry.

Binding a session strictly to an IP address is often unreliable because mobile networks, NAT gateways and corporate proxies can change or share IP addresses.

Use contextual signals according to a defined risk model rather than treating IP addresses as identity.

## **13.5. CSRF and XSS**

### **Cross-site request forgery**

CSRF exploits the browser's automatic inclusion of credentials, such as cookies, in certain requests.

Defenses include:

- Anti-forgery tokens.
- Appropriate `SameSite` configuration.
- Origin validation where applicable.
- Correct use of HTTP methods.
- Avoiding state-changing GET requests.

### **Cross-site scripting**

XSS permits unintended scripts to execute in the application's origin.

Defenses include:

- Context-aware output encoding.
- Appropriate input handling.
- Content Security Policy.
- Safe rendering frameworks.
- Avoiding unsafe HTML insertion.

`HttpOnly` helps reduce direct script access to session cookies. It does not make an application immune to XSS-driven authorized requests.

## **13.6. Token revocation limitations**

Suppose a self-contained JWT has five minutes remaining before expiry.

The user logs out.

If resource servers validate only the signature and expiry:

```plaintext
JWT remains cryptographically valid until expiration.
```

Possible revocation designs include:

| Technique                 | Benefit                               | Cost                             |
| ------------------------- | ------------------------------------- | -------------------------------- |
| Short-lived access tokens | Bounds exposure duration              | More frequent refresh            |
| Token denylist            | Targeted revocation                   | Shared state lookup              |
| Session status validation | Session-wide invalidation             | External dependency              |
| Credential version        | Invalidate affected older credentials | Version lookup or propagation    |
| Token introspection       | Central authority                     | Network dependency               |
| Signing-key removal       | Broad emergency invalidation          | Large impact on legitimate users |

Signing keys should not normally be rotated for individual user logout.

## **13.7. Redis persistence and crash recovery**

Redis can be configured with several persistence approaches.

| Mechanism      | Description                                |
| -------------- | ------------------------------------------ |
| No persistence | In-memory dataset without durable recovery |
| RDB            | Periodic dataset snapshots                 |
| AOF            | Records modifying operations for replay    |
| RDB + AOF      | Combines snapshot and log-based approaches |

Redis persistence supports different recovery and performance trade-offs. Actual loss exposure depends on persistence settings, synchronization behavior, replication and the failure type.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://redis.io\&sz=32)

Docs



With only snapshot recovery, updates after the last recoverable snapshot may be lost.

With an appropriate durable log, some or all later committed changes may be recoverable.

However, for authentication sessions, recovering old data is not always desirable.

If session state is restored from an older image, previously revoked sessions must not regain validity.

For some banking workloads, forcing users to reauthenticate after catastrophic session-store recovery is safer than attempting to recover every historical session.

## **13.8. Recovery Point Objective and Recovery Time Objective**

Consider two state categories:

| Category                         | Illustrative RPO objective                    | Illustrative RTO objective                     |
| -------------------------------- | --------------------------------------------- | ---------------------------------------------- |
| Committed financial ledger       | Zero loss for defined failure scenarios       | Within agreed critical-service target          |
| Non-critical session preferences | Loss may be acceptable                        | Quickly recreate                               |
| Authentication session           | Policy-dependent; revocation loss is critical | Restore validation or require reauthentication |
| Reconstructable cache            | Complete loss may be acceptable               | Rebuild within service objectives              |

These are architecture examples, not universally applicable regulatory requirements.

A system design team should explicitly define which state loss is tolerable and which is prohibited.

# **14. Technology Comparison and Implementation Investigation**

## **14.1. State storage technologies**

| Technology          | Typical purpose                      | Persistence                           | Shared state       |
| ------------------- | ------------------------------------ | ------------------------------------- | ------------------ |
| C# dictionary       | Local application data               | No                                    | No                 |
| `IMemoryCache`      | Local cache                          | No                                    | No                 |
| `IDistributedCache` | Distributed-cache abstraction        | Provider-dependent                    | Provider-dependent |
| Redis               | Fast sessions and caching            | Configurable                          | Yes                |
| SQL Server          | Durable relational state             | Yes, subject to configuration         | Yes                |
| PostgreSQL          | Durable relational state             | Yes, subject to configuration         | Yes                |
| DynamoDB            | Managed key-value/document state     | Service-dependent guarantees          | Yes                |
| Azure Cosmos DB     | Distributed document/key-value state | Service-dependent guarantees          | Yes                |
| Kafka               | Durable ordered event history        | Configurable retention and durability | Yes                |

An abstraction such as `IDistributedCache` does not itself provide transactional semantics, distributed locking or a strong consistency guarantee.

## **14.2. ASP.NET Core state management**

| Mechanism                 | Scope                                    |
| ------------------------- | ---------------------------------------- |
| `HttpContext.Items`       | Current request                          |
| Scoped dependency         | Usually current request                  |
| Singleton dependency      | Application process                      |
| `IMemoryCache`            | Application process                      |
| `ISession`                | Logical browser session                  |
| `IDistributedCache`       | External or provider-defined cache scope |
| Cookie authentication     | Protected authentication ticket          |
| JWT bearer authentication | Token validation per request             |
| EF Core `DbContext`       | Unit-of-work and entity tracking context |

Two particularly important ASP.NET Core concepts are often confused:

### `ISession`

Stores temporary application session data.

Examples:

```plaintext
Selected account
Language preference
Wizard progress
```

### **Authentication middleware**

Establishes the request's identity and authentication context.

```csharp
HttpContext.User
```

Using `AddSession()` does not automatically authenticate users.

Likewise, authenticating through a JWT does not automatically create an ASP.NET Core `ISession`.

## **14.3. ASP.NET Core session internals**

A conceptual request lifecycle looks like this:

```plaintext
Incoming HTTP request
        ↓
Session middleware
        ↓
Read protected session cookie
        ↓
Construct ISession abstraction
        ↓
Application accesses session
        ↓
Load backing cache data
        ↓
Read or modify values
        ↓
Commit/refresh cache state
        ↓
Complete HTTP response
```

Microsoft's session implementation uses a cache-backed session record and does not serialize all concurrent requests for a session with locks. Concurrent updates can overwrite each other, including when requests modify different keys in the same session. Calling `LoadAsync` explicitly also avoids a synchronous initial session load when session methods are subsequently accessed.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn+1



Do not use `ISession` as the authoritative storage engine for banking ledger operations.

## **14.4. Redis key structure**

A session can be represented as a string containing JSON:

```redis
SET session:abc123 '{"userId":"CUS-1001","version":1}' EX 900
```

Or as a Redis hash:

```redis
HSET session:abc123 userId CUS-1001 version 1
EXPIRE session:abc123 900
```

Inspect the remaining lifetime:

```redis
TTL session:abc123
```

Refresh its lifetime:

```redis
EXPIRE session:abc123 900
```

Invalidate the session:

```redis
DEL session:abc123
```

Important Redis expiration behavior:

| Command           | Effect                                              |
| ----------------- | --------------------------------------------------- |
| `TTL`             | Remaining lifetime in seconds                       |
| `PTTL`            | Remaining lifetime in milliseconds                  |
| `EXPIRE`          | Set relative expiration in seconds                  |
| `EXPIREAT`        | Set an absolute Unix-time expiration                |
| `SET ... EX`      | Write a value with expiration                       |
| `SET ... KEEPTTL` | Replace a value while retaining its existing expiry |
| `PERSIST`         | Remove expiration                                   |

A plain `SET` that overwrites a key can remove its previous expiration. In-place hash-field modifications generally preserve the key's existing TTL.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://redis.io\&sz=32)

Docs+1



## **14.5. Expiration versus eviction**

These terms are different.

**Expiration:** A key has reached its configured lifetime.

**Eviction:** Redis removes a key to satisfy its configured memory-management policy.

A valid session may be evicted before it expires.

For authentication-related sessions, consider:

- A dedicated Redis deployment or otherwise appropriate resource isolation.
- An explicit memory policy.
- Adequate capacity.
- Monitoring for evictions.
- Defined behavior on memory exhaustion.

A `noeviction` policy avoids silently removing sessions because of memory limits, but can instead cause new writes to fail when capacity is exhausted.

## **14.6. ASP.NET Core web farm key management**

Sharing Redis session data alone is not sufficient for every ASP.NET Core web farm scenario.

Application instances may also need compatible ASP.NET Core Data Protection keys and application configuration.

```plaintext
Instance A ─┐
Instance B ─┼── Shared Data Protection key ring
Instance C ─┘
```

If Instance A protects a cookie using a key unavailable to Instance B, Instance B may not be able to read that cookie.

Microsoft documents shared cache and Data Protection configuration as important considerations for ASP.NET Core web farms.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://learn.microsoft.com\&sz=32)

Microsoft Learn



Protect the shared key ring against unauthorized access and ensure compatible application names, key configuration and authentication schemes.

# **15. C# and .NET Implementations**

The following implementations are standalone examples. They demonstrate individual state-management mechanisms rather than forming a cumulative project.

## **15.1. Stateful versus stateless C# classes**

### **Stateful implementation**

```csharp
public sealed class StatefulCalculator
{
    private decimal _total;

    public decimal Add(decimal value)
    {
        _total += value;
        return _total;
    }
}
```

Usage:

```csharp
var calculator = new StatefulCalculator();

Console.WriteLine(calculator.Add(10)); // 10
Console.WriteLine(calculator.Add(20)); // 30
Console.WriteLine(calculator.Add(5));  // 35
```

The output depends on the calculator's retained state.

### **Stateless implementation**

```csharp
public sealed class StatelessCalculator
{
    public decimal Add(decimal currentTotal, decimal value)
    {
        return currentTotal + value;
    }
}
```

Usage:

```csharp
var calculator = new StatelessCalculator();

Console.WriteLine(calculator.Add(10, 20)); // 30
Console.WriteLine(calculator.Add(30, 5));  // 35
```

The required state is supplied explicitly.

The stateless method can execute on any equivalent instance without requiring the previous instance's memory.

## **15.2. Application process state**

```csharp
public sealed class ApplicationCounter
{
    private long _counter;

    public long Increment()
    {
        return Interlocked.Increment(ref _counter);
    }

    public long Current => Interlocked.Read(ref _counter);
}
```

Register it with dependency injection:

```csharp
builder.Services.AddSingleton<ApplicationCounter>();
```

Every request handled by the same application process shares that singleton instance.

However, if three application instances are deployed:

```plaintext
Application A: Counter = 100
Application B: Counter = 250
Application C: Counter = 175
```

The three values are independent.

`Interlocked` provides atomicity for supported operations within the process. It does not coordinate state across multiple machines.

For a distributed counter, use an external atomic operation or an appropriate database transaction.

## **15.3. Cryptographically secure session identifier generation**

```csharp
using System.Security.Cryptography;

public static class SessionIdGenerator
{
    public static string Generate()
    {
        byte[] bytes = RandomNumberGenerator.GetBytes(32);

        return Convert.ToBase64String(bytes)
            .Replace("+", "-")
            .Replace("/", "_")
            .TrimEnd('=');
    }
}
```

This creates a URL-safe representation of 256 random bits.

Usage:

```csharp
string sessionId = SessionIdGenerator.Generate();
```

The resulting identifier should be treated as a credential.

Do not log actual production session identifiers.

For server-side lookup, the identifier can be hashed:

```csharp
using System.Security.Cryptography;
using System.Text;

public static class SessionIdHasher
{
    public static string Hash(string sessionId)
    {
        byte[] data = Encoding.UTF8.GetBytes(sessionId);

        byte[] digest = SHA256.HashData(data);

        return Convert.ToHexString(digest);
    }
}
```

For a sufficiently high-entropy random session token, SHA-256 is an appropriate illustrative lookup hash. Password hashing is a different problem and requires specialized password-hashing algorithms.

## **15.4. Implementing session expiration in C#**

The following implementation models:

- Session creation time.
- Last activity time.
- Idle expiration.
- Absolute expiration.
- Session revocation.
- Atomic validation and activity updates within one process.

```csharp
public sealed class SessionState
{
    private readonly object _gate = new();

    private readonly DateTimeOffset _createdAt;
    private readonly TimeSpan _idleTimeout;
    private readonly TimeSpan _absoluteTimeout;

    private DateTimeOffset _lastActivityAt;
    private bool _revoked;

    public SessionState(
        DateTimeOffset createdAt,
        TimeSpan idleTimeout,
        TimeSpan absoluteTimeout)
    {
        if (idleTimeout <= TimeSpan.Zero)
            throw new ArgumentOutOfRangeException(
                nameof(idleTimeout));

        if (absoluteTimeout <= TimeSpan.Zero)
            throw new ArgumentOutOfRangeException(
                nameof(absoluteTimeout));

        _createdAt = createdAt;
        _lastActivityAt = createdAt;
        _idleTimeout = idleTimeout;
        _absoluteTimeout = absoluteTimeout;
    }

    private DateTimeOffset GetDeadline()
    {
        var idleExpiry =
            _lastActivityAt + _idleTimeout;

        var absoluteExpiry =
            _createdAt + _absoluteTimeout;

        return idleExpiry < absoluteExpiry
            ? idleExpiry
            : absoluteExpiry;
    }

    public DateTimeOffset ExpiresAt
    {
        get
        {
            lock (_gate)
            {
                return GetDeadline();
            }
        }
    }

    public bool ValidateAndTouch(DateTimeOffset now)
    {
        lock (_gate)
        {
            if (_revoked || now >= GetDeadline())
                return false;

            if (now < _createdAt)
                return false;

            if (now > _lastActivityAt)
                _lastActivityAt = now;

            return true;
        }
    }

    public void Revoke()
    {
        lock (_gate)
        {
            _revoked = true;
        }
    }
}
```

### **Example usage**

```csharp
var createdAt = DateTimeOffset.Parse(
    "2026-12-28T09:00:00Z");

var session = new SessionState(
    createdAt,
    TimeSpan.FromMinutes(15),
    TimeSpan.FromHours(1));

bool active1 = session.ValidateAndTouch(
    createdAt.AddMinutes(10));

Console.WriteLine(active1);
// Expected: True

Console.WriteLine(session.ExpiresAt);
// Expected: 09:25 UTC

bool active2 = session.ValidateAndTouch(
    createdAt.AddMinutes(30));

Console.WriteLine(active2);
// Expected: False
```

A new request at 09:30 cannot extend a session that already expired at 09:25.

### **Implementation limitations**

This example:

- Coordinates threads within one process.
- Does not share session state between application instances.
- Does not persist state.
- Does not implement real authentication.
- Assumes timestamps come from a trusted server-side time source.

In a distributed implementation, the atomic validation and touch operation must be moved to the authoritative distributed store.

## **15.5. ASP.NET Core session configuration**

Create a standalone web application:

```bash
dotnet new web -n SessionDemo
cd SessionDemo
```

Replace `Program.cs` with:

```csharp
var builder = WebApplication.CreateBuilder(args);

// Local process-backed implementation of IDistributedCache.
// Despite the name, it is not shared across separate servers.
builder.Services.AddDistributedMemoryCache();

builder.Services.AddSession(options =>
{
    options.Cookie.Name = "__Host-demo-session";

    options.Cookie.Path = "/";
    options.Cookie.HttpOnly = true;
    options.Cookie.SecurePolicy =
        CookieSecurePolicy.Always;

    options.Cookie.SameSite =
        SameSiteMode.Lax;

    options.IdleTimeout =
        TimeSpan.FromMinutes(15);

    options.IOTimeout =
        TimeSpan.FromSeconds(2);
});

var app = builder.Build();

app.UseHttpsRedirection();
app.UseSession();

app.MapGet("/session", async (HttpContext context) =>
{
    await context.Session.LoadAsync(
        context.RequestAborted);

    return Results.Ok(new
    {
        Language =
            context.Session.GetString("language"),

        Instance =
            Environment.MachineName,

        Process =
            Environment.ProcessId
    });
});

app.MapPost(
    "/session/language/{language}",
    async (string language, HttpContext context) =>
{
    if (language != "en" && language != "vi")
    {
        return Results.BadRequest(
            "Unsupported language.");
    }

    await context.Session.LoadAsync(
        context.RequestAborted);

    context.Session.SetString(
        "language",
        language);

    await context.Session.CommitAsync(
        context.RequestAborted);

    return Results.NoContent();
});

app.Run();
```

This is an unauthenticated development demonstration for temporary preferences, not an authentication or banking API.

The session is kept in application process memory.

### **Expected behavior**

```plaintext
POST /session/language/en
```

Creates or modifies a session preference.

Then:

```plaintext
GET /session
```

May return:

```json
{
  "language": "en",
  "instance": "APP-SERVER-01",
  "process": 10521
}
```

If the process restarts, the in-memory session data is lost.

The browser may still hold a session cookie, but the corresponding data no longer exists.

## **15.6. Redis-backed ASP.NET Core sessions**

Install the Redis caching provider:

```bash
dotnet add package Microsoft.Extensions.Caching.StackExchangeRedis
```

Replace:

```csharp
builder.Services.AddDistributedMemoryCache();
```

With:

```csharp
builder.Services.AddStackExchangeRedisCache(options =>
{
    options.Configuration =
        builder.Configuration.GetConnectionString("Redis");

    options.InstanceName = "session-demo:";
});
```

Example local development configuration:

```json
{
  "ConnectionStrings": {
    "Redis": "localhost:6379"
  }
}
```

For production, configure authentication, private connectivity, TLS and managed secret handling appropriately.

Now session data can reside outside the application process.

```plaintext
GET request handled by Instance A
              ↓
           Redis

Next request handled by Instance B
              ↓
           Redis
```

### **Sharing Data Protection keys**

For a controlled local web-farm lab:

```csharp
using Microsoft.AspNetCore.DataProtection;
using System.IO;

builder.Services
    .AddDataProtection()
    .SetApplicationName("SessionDemo")
    .PersistKeysToFileSystem(
        new DirectoryInfo("/shared/key-ring"));
```

All participating instances need access to the same compatible key ring.

The example file location is intentionally illustrative. Production key storage requires access controls, suitable encryption at rest, backup and key lifecycle management.

## **15.7. Redis session validation with atomic Lua execution**

Consider the following session hash:

```plaintext
session:{opaque-id-hash}

    userId       = CUS-1001
    createdAtMs  = 1760000000000
    lastActiveMs = 1760000010000
    absoluteMs   = 1760003600000
    revoked      = 0
```

Requirements:

1. Read the session.
2. Check revocation.
3. Check idle expiration.
4. Check absolute expiration.
5. Update activity.
6. Update key expiration.
7. Prevent concurrent operations from interleaving within those steps.

A Redis Lua script can perform these operations atomically on the Redis node executing the script.

```lua
local key = KEYS[1]
local idleMs = tonumber(ARGV[1])

if not idleMs or idleMs <= 0 then
    return redis.error_reply("Invalid idle timeout")
end

local parts = redis.call(
    "HMGET",
    key,
    "userId",
    "lastActiveMs",
    "absoluteMs",
    "revoked"
)

local userId = parts[1]

if not userId then
    return {0, "NOT_FOUND"}
end

if parts[4] ~= "0" then
    return {0, "REVOKED"}
end

local last = tonumber(parts[2])
local absolute = tonumber(parts[3])

if not last or not absolute then
    return {0, "INVALID_STATE"}
end

local serverTime = redis.call("TIME")

local now =
    tonumber(serverTime[1]) * 1000
    + math.floor(tonumber(serverTime[2]) / 1000)

local idleDeadline = last + idleMs
local deadline = math.min(idleDeadline, absolute)

if now >= deadline then
    redis.call("DEL", key)
    return {0, "EXPIRED"}
end

local newLast = math.max(last, now)
local newDeadline = math.min(
    newLast + idleMs,
    absolute
)

redis.call(
    "HSET",
    key,
    "lastActiveMs",
    newLast
)

redis.call(
    "PEXPIREAT",
    key,
    newDeadline
)

return {1, userId}
```

The script uses Redis server time rather than permitting the client to supply its own activity timestamp.

The expiry update is capped by the absolute deadline.

### **Why atomic execution matters**

Without atomic execution:

```plaintext
GET session
        ↓
Concurrent logout deletes session
        ↓
Original request writes the session back
        ↓
Revoked session may accidentally reappear
```

With the script, these separate commands execute without another client's command interleaving inside that operation.

This gives atomicity within the executing Redis node. It does not guarantee durable, globally linearizable behavior across a failover.

## **15.8. Redis integration using C#**

Install the Redis client:

```bash
dotnet add package StackExchange.Redis
```

A conceptual session service:

```csharp
using StackExchange.Redis;

public sealed class RedisSessionService
{
    private readonly IDatabase _database;
    private readonly string _validationScript;

    public RedisSessionService(
        IConnectionMultiplexer connection,
        string validationScript)
    {
        _database = connection.GetDatabase();

        _validationScript = validationScript;
    }

    public async Task<RedisResult> ValidateAsync(
        string sessionIdHash,
        TimeSpan idleTimeout)
    {
        RedisKey key = $"session:{sessionIdHash}";

        return await _database.ScriptEvaluateAsync(
            _validationScript,
            new RedisKey[] { key },
            new RedisValue[]
            {
                (long)idleTimeout.TotalMilliseconds
            });
    }

    public Task<bool> RevokeAsync(
        string sessionIdHash)
    {
        RedisKey key = $"session:{sessionIdHash}";

        return _database.KeyDeleteAsync(key);
    }
}
```

This assumes session creation has already stored the required hash fields and assigned an expiration.

Use a long-lived `ConnectionMultiplexer` rather than establishing a new Redis connection for every request.

Production integration still requires:

- Connection and command timeouts.
- Authentication.
- Resource limits.
- Typed response handling.
- Cancellation and request deadlines.
- Observability.
- Revocation consistency policies.
- Safe session creation without reusing old identifiers.

## **15.9. JWT bearer authentication in ASP.NET Core**

Install the authentication provider version compatible with your target .NET framework:

```bash
dotnet add package Microsoft.AspNetCore.Authentication.JwtBearer
```

Example:

```csharp
using Microsoft.AspNetCore.Authentication.JwtBearer;

var builder = WebApplication.CreateBuilder(args);

builder.Services
    .AddAuthentication(
        JwtBearerDefaults.AuthenticationScheme)
    .AddJwtBearer(options =>
    {
        options.Authority =
            "https://identity.example.com";

        options.Audience = "banking-api";

        options.RequireHttpsMetadata = true;
        options.MapInboundClaims = false;
    });

builder.Services.AddAuthorization(options =>
{
    options.AddPolicy("AccountsRead", policy =>
    {
        policy.RequireAuthenticatedUser();

        policy.RequireAssertion(context =>
            context.User
                .FindAll("scope")
                .SelectMany(claim =>
                    claim.Value.Split(
                        ' ',
                        StringSplitOptions.RemoveEmptyEntries))
                .Contains("accounts.read"));
    });
});

var app = builder.Build();

app.UseAuthentication();
app.UseAuthorization();

app.MapGet("/identity", (
    System.Security.Claims.ClaimsPrincipal user) =>
{
    return Results.Ok(new
    {
        UserId =
            user.FindFirst("sub")?.Value
    });
})
.RequireAuthorization("AccountsRead");

app.Run();
```

The identity-provider URL is a placeholder. This example requires a correctly configured trusted authorization server to run successfully.

The important property is that the API validates the token using trusted issuer configuration rather than trusting a user identifier supplied in the HTTP body.

In a real account endpoint, resource ownership and current business authorization must also be enforced.

## **15.10. Durable state with optimistic concurrency in SQL Server**

Consider a session record stored in a relational database.

```sql
CREATE TABLE AuthSession
(
    SessionIdHash BINARY(32) NOT NULL PRIMARY KEY,
    UserId BIGINT NOT NULL,
    CreatedAt DATETIME2 NOT NULL,
    LastActivityAt DATETIME2 NOT NULL,
    AbsoluteExpiresAt DATETIME2 NOT NULL,
    RevokedAt DATETIME2 NULL,
    Version BIGINT NOT NULL
);
```

An optimistic update can use:

```sql
DECLARE @Now DATETIME2 = SYSUTCDATETIME();

UPDATE AuthSession
SET LastActivityAt =
        CASE
            WHEN @Now > LastActivityAt
            THEN @Now
            ELSE LastActivityAt
        END,
    Version = Version + 1
WHERE SessionIdHash = @SessionIdHash
  AND Version = @ExpectedVersion
  AND RevokedAt IS NULL
  AND AbsoluteExpiresAt > @Now
  AND DATEADD(
        SECOND,
        @IdleTimeoutSeconds,
        LastActivityAt
      ) > @Now;
```

If exactly one row is affected, the guarded update succeeded.

If zero rows are affected, possible causes include:

- A concurrent update changed the version.
- The session was revoked.
- The session expired.
- The record no longer exists.

The caller must resolve the outcome instead of assuming the session remains valid.

The same general concurrency principle applies to many types of persistent business state. We will explore it in greater depth in later database and distributed systems lessons.

# **16. Enterprise Banking Case Study**

## **16.1. Business scenario**

Design the state-management architecture for a digital banking platform supporting:

- Internet banking.
- Mobile banking.
- Account inquiries.
- Domestic transfers.
- Payment authorization.
- Transaction history.
- Device management.
- Logout from one or all devices.
- Session timeout.
- Fraud monitoring.
- Horizontal application scaling.

Assume the following illustrative scale:

| Requirement                   | Target     |
| ----------------------------- | ---------- |
| Registered customers          | 10 million |
| Retained sessions during peak | 1 million  |
| Authenticated traffic         | 20,000 RPS |
| Peak transfer submissions     | 1,000 RPS  |
| Idle session timeout          | 10 minutes |
| Absolute session timeout      | 60 minutes |
| Access token lifetime         | 5 minutes  |

These timeout values are example design inputs, not universal banking requirements.

They must ultimately be approved through business, security and risk assessment.

## **16.2. Proposed architecture**

\#chatgpt-mermaid-\_r_7po\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7po\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7po\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7po\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_7po\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7po\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7po\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7po\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7po\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7po\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7po\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7po\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7po\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7po\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7po\_ p{margin:0;}#chatgpt-mermaid-\_r_7po\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7po\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7po\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7po\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_7po\_ .label text,#chatgpt-mermaid-\_r_7po\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7po\_ .node rect,#chatgpt-mermaid-\_r_7po\_ .node circle,#chatgpt-mermaid-\_r_7po\_ .node ellipse,#chatgpt-mermaid-\_r_7po\_ .node polygon,#chatgpt-mermaid-\_r_7po\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_7po\_ .rough-node .label text,#chatgpt-mermaid-\_r_7po\_ .node .label text,#chatgpt-mermaid-\_r_7po\_ .image-shape .label,#chatgpt-mermaid-\_r_7po\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_7po\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_7po\_ .rough-node .label,#chatgpt-mermaid-\_r_7po\_ .node .label,#chatgpt-mermaid-\_r_7po\_ .image-shape .label,#chatgpt-mermaid-\_r_7po\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_7po\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_7po\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7po\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7po\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_7po\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_7po\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_7po\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_7po\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_7po\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_7po\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_7po\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7po\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7po\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_7po\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7po\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_7po\_ .icon-shape,#chatgpt-mermaid-\_r_7po\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_7po\_ .icon-shape p,#chatgpt-mermaid-\_r_7po\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_7po\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_7po\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_7po\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_7po\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_7po\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_7po\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7po\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7po\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7po\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7po\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7po\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7po\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7po\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7po\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_7po\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7po\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7po\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7po\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7po\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7po\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7po\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7po\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_7po\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_7po\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_7po\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_7po\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_7po\_ .node rect,#chatgpt-mermaid-\_r_7po\_ .node circle,#chatgpt-mermaid-\_r_7po\_ .node ellipse,#chatgpt-mermaid-\_r_7po\_ .node polygon,#chatgpt-mermaid-\_r_7po\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_7po\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_7po\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_7po\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_7po\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7po\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}BrowserEdge Gateway / WAFMobile ApplicationBackend-for-FrontendAPI GatewayIdentity ProviderDistributed Session StoreAuthoritative Auth andRevocation StoreAccount ServicePayment ServiceNotification ServiceCore Banking LedgerTransactional OutboxEvent BrokerFraud and Risk Service

### **Component responsibilities**

| Component                | Responsibility                                 |
| ------------------------ | ---------------------------------------------- |
| Edge gateway             | TLS, routing and edge security                 |
| BFF                      | Browser-facing session and token handling      |
| Identity provider        | Authentication and token issuance              |
| Session store            | Active session metadata and temporary state    |
| Authentication authority | Credential lifecycle and revocation decisions  |
| API gateway              | Routing and applicable token/policy validation |
| Account service          | Account queries and resource authorization     |
| Payment service          | Transfer lifecycle and business invariants     |
| Ledger                   | Authoritative durable financial state          |
| Event broker             | Distribution of committed business events      |
| Fraud service            | Risk and transaction assessment                |

## **16.3. State ownership matrix**

| State                        | Owner                       | Storage strategy                       | Loss tolerance          |
| ---------------------------- | --------------------------- | -------------------------------------- | ----------------------- |
| Customer credentials         | Identity provider           | Durable security store                 | Very low                |
| Session identifier mapping   | Session service             | Redis or equivalent                    | Policy-dependent        |
| Session revocation authority | Identity service            | Appropriately consistent durable store | Very low                |
| Last session activity        | Session service             | Shared session store                   | Limited                 |
| User language                | Customer preference service | Durable DB or session cache            | Moderate                |
| Account balance              | Ledger/account authority    | Transactional database                 | Very low                |
| Transfer status              | Payment service             | Transactional database                 | Very low                |
| Idempotency records          | Payment service             | Durable transaction store              | Very low                |
| Cached account summary       | Query/cache service         | Redis or local cache                   | High if reconstructable |
| Audit trail                  | Audit infrastructure        | Durable protected storage              | Very low                |
| Active socket                | Notification node           | Process memory                         | Reconnectable           |

Notice that Redis is not required to hold every piece of state.

The appropriate storage technology depends on ownership, durability, consistency and lifecycle requirements.

## **16.4. Login request flow**

Session StoreIdentity ProviderBanking BFFCustomerSession StoreIdentity ProviderBanking BFFCustomer#chatgpt-mermaid-\_r_7pv\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7pv\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7pv\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7pv\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_7pv\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7pv\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7pv\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7pv\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7pv\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7pv\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7pv\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7pv\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7pv\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7pv\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7pv\_ p{margin:0;}#chatgpt-mermaid-\_r_7pv\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_7pv\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7pv\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7pv\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_7pv\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7pv\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_7pv\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_7pv\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_7pv\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_7pv\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_7pv\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_7pv\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_7pv\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_7pv\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_7pv\_ .labelText,#chatgpt-mermaid-\_r_7pv\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_7pv\_ .loopText,#chatgpt-mermaid-\_r_7pv\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_7pv\_ .sectionTitle,#chatgpt-mermaid-\_r_7pv\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_7pv\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_7pv\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_7pv\_ .noteText,#chatgpt-mermaid-\_r_7pv\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_7pv\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_7pv\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_7pv\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_7pv\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_7pv\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_7pv\_ .actor-man circle,#chatgpt-mermaid-\_r_7pv\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_7pv\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_7pv\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_7pv\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7pv\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7pv\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7pv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7pv\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7pv\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7pv\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7pv\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7pv\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_7pv\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7pv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7pv\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7pv\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7pv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7pv\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7pv\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7pv\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Start loginInitiate authenticationAuthentication challengeCredentials and required verificationSuccessful authentication resultCreate authenticated sessionSuccessProtected session cookieRequest account dashboardValidate sessionValid sessionAuthorized dashboard

Authentication secrets and token values must not be included in standard request logs or session audit messages.

## **16.5. Bank transfer execution**

LedgerFraud ServicePayment ServiceSession AuthorityAPI/BFFCustomerLedgerFraud ServicePayment ServiceSession AuthorityAPI/BFFCustomer#chatgpt-mermaid-\_r_7q6\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_7q6\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7q6\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_7q6\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_7q6\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_7q6\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_7q6\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_7q6\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_7q6\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_7q6\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_7q6\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_7q6\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7q6\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7q6\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_7q6\_ p{margin:0;}#chatgpt-mermaid-\_r_7q6\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_7q6\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7q6\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7q6\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_7q6\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_7q6\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_7q6\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_7q6\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_7q6\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_7q6\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_7q6\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_7q6\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_7q6\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_7q6\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_7q6\_ .labelText,#chatgpt-mermaid-\_r_7q6\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_7q6\_ .loopText,#chatgpt-mermaid-\_r_7q6\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_7q6\_ .sectionTitle,#chatgpt-mermaid-\_r_7q6\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_7q6\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_7q6\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_7q6\_ .noteText,#chatgpt-mermaid-\_r_7q6\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_7q6\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_7q6\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_7q6\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_7q6\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_7q6\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_7q6\_ .actor-man circle,#chatgpt-mermaid-\_r_7q6\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_7q6\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_7q6\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_7q6\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_7q6\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_7q6\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_7q6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7q6\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_7q6\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_7q6\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_7q6\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7q6\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_7q6\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_7q6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7q6\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_7q6\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_7q6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7q6\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_7q6\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_7q6\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Submit transfer + idempotency keyValidate authentication sessionAuthenticated contextAuthorized transfer requestValidate ownership and payment rulesRisk assessmentDecisionEnforce required transaction authorizationCommit ledger transactionCommitted resultTransfer statusResponse

### **Critical architectural distinction**

The authentication session may authorize the customer to interact with the banking system.

It must not be the authoritative mechanism for determining whether:

- An account has sufficient funds.
- A payment has already been posted.
- A transaction authorization has been consumed.
- A transfer is completed.

These decisions belong to the relevant business components and durable stores.

## **16.6. Session expiration during a transfer**

Consider the following situation:

```plaintext
09:00:00 Session created
09:59:55 Customer submits transfer
09:59:56 Transfer authorization succeeds
10:00:00 Session expires
10:00:01 Transfer commits
```

Should the transfer commit?

There is no universally correct answer without the business requirements.

### **Policy A: Authorization at operation acceptance**

A transfer that was accepted while the session and transaction authorization were valid may complete afterward.

### **Policy B: Authorization required at commit**

The transfer must satisfy authentication and authorization validity requirements at the commit boundary.

### **Policy C: Independent transaction authorization**

The payment uses a separate short-lived, operation-bound authorization record.

This can separate interactive session lifetime from financial transaction lifetime.

A solution architect must make this decision explicit in collaboration with business, security and risk owners.

## **16.7. Preventing duplicate transfers after session failure**

Suppose:

```plaintext
1. Customer submits transfer.
2. Ledger transaction commits.
3. Session connection fails before response reaches customer.
4. Customer signs in again.
5. Customer retries the transfer.
```

The session is different, but the intended business operation may be the same.

The system requires durable idempotency handling that is not limited to the old session.

```plaintext
Idempotency scope:
    Customer or authorized caller
    Operation type
    Idempotency key
```

Example:

```json
{
  "idempotencyKey": "transfer-request-7781",
  "sourceAccountId": "ACC-1001",
  "destinationAccountId": "ACC-2001",
  "amount": 500.00
}
```

The payment service stores the operation's identity, payload association and durable result.

A repeated request with the same scoped idempotency key must not create another transfer. A conflicting payload associated with that key must be rejected or otherwise handled according to an explicit contract.

## **16.8. Session-store disaster recovery**

A banking session-store recovery policy could distinguish:

### **Application node failure**

- Route requests to a healthy instance.
- Continue using shared session state.

### **Session primary failure**

- Fail over to a replica.
- Verify state safety according to the revocation and consistency requirements.
- Temporarily reject operations that cannot be validated safely.

### **Complete session-store loss**

- Invalidate affected sessions.
- Require customer reauthentication.
- Reconstruct eligible non-critical preferences.
- Preserve durable business state.
- Reconnect notification clients.

### **Business database failure**

- Follow the independent ledger/database recovery strategy.
- Do not reconstruct financial balances from browser or session records.

The business system must remain correct even when every user session is lost.

# **17. Practical Laboratories**

These laboratories are designed to be run independently on a local development machine. Use test identities and synthetic data only.

## **Laboratory 1 — Local state and process restart**

**Objective:** Demonstrate that application memory is not durable.

Create a console application:

```bash
dotnet new console -n LocalStateLab
cd LocalStateLab
```

Use:

```csharp
var sessions =
    new Dictionary<string, string>();

sessions["session-1"] = "CUS-1001";
sessions["session-2"] = "CUS-1002";

Console.WriteLine(
    $"Session count: {sessions.Count}");

Console.WriteLine("Press Enter to exit.");

Console.ReadLine();
```

Procedure:

1. Start the application.
2. Observe its two in-memory session records.
3. Stop it.
4. Modify the program so that it creates an empty dictionary without inserting the two records.
5. Restart it.

Expected result:

```plaintext
Session count: 0
```

The previously created objects did not survive process termination.

## **Laboratory 2 — ASP.NET Core memory-backed sessions**

**Objective:** Observe cookies and session persistence between HTTP requests.

Run the application from Section 15.5 using a trusted local HTTPS development certificate.

```bash
dotnet dev-certs https --trust

dotnet run --urls "https://localhost:7041"
```

Store the returned cookie:

```bash
curl -c cookies.txt \
  -X POST \
  https://localhost:7041/session/language/en
```

Send the cookie:

```bash
curl -b cookies.txt \
  https://localhost:7041/session
```

Expected:

```json
{
  "language": "en",
  "instance": "...",
  "process": 12345
}
```

Restart the application and repeat the GET request.

Expected:

```json
{
  "language": null,
  "instance": "...",
  "process": 12346
}
```

The process ID is illustrative and will differ.

Inspect the cookie using browser developer tools or the local cookie file. Treat this file as sensitive and delete it when the lab is complete.

## **Laboratory 3 — Redis expiration**

**Objective:** Understand TTL and automatic key deletion.

Start a local Redis instance with Docker:

```bash
docker run --rm \
  --name redis-state-lab \
  -p 127.0.0.1:6379:6379 \
  redis:7
```

In a second terminal:

```bash
docker exec -it redis-state-lab redis-cli
```

Execute:

```redis
SET session:test customer-100 EX 10
TTL session:test
GET session:test
```

Expected initial results:

```plaintext
OK
(integer) 10
"customer-100"
```

After more than ten seconds:

```redis
GET session:test
TTL session:test
```

Expected:

```plaintext
(nil)
(integer) -2
```

A TTL result of `-2` means the key does not exist.

Now create a session with a longer expiration:

```redis
SET session:test customer-100 EX 60
TTL session:test
SET session:test customer-200
TTL session:test
```

Expected final TTL:

```plaintext
(integer) -1
```

The ordinary replacement `SET` removed the previous expiration.

Correct it using:

```redis
SET session:test customer-200 EX 60
```

Or preserve the existing TTL during a suitable replacement:

```redis
SET session:test customer-300 KEEPTTL
```

## **Laboratory 4 — Shared sessions across application instances**

**Objective:** Demonstrate replaceable application instances.

Use the Redis-backed configuration from Section 15.6.

Configure the shared key ring and start two application processes:

```bash
dotnet run --urls "https://localhost:7041"
```

```bash
dotnet run --urls "https://localhost:7042"
```

Create the preference through Instance A:

```bash
curl -c cookies.txt \
  -X POST \
  https://localhost:7041/session/language/vi
```

Retrieve it through Instance B:

```bash
curl -b cookies.txt \
  https://localhost:7042/session
```

Expected result:

```json
{
  "language": "vi",
  "instance": "...",
  "process": 67890
}
```

Cookies are not scoped by TCP port, which allows the same host cookie to be used for both local endpoints when its other constraints are satisfied.

Now stop Instance A and repeat the request through Instance B.

Expected:

- The selected language remains available.
- The request no longer depends on Instance A's application memory.
- The Redis session must still exist.
- The shared cookie protection configuration must remain compatible.

## **Laboratory 5 — Lost-update simulation**

**Objective:** Observe why non-atomic read-modify-write operations are unsafe.

Initial state:

```redis
SET counter:lab 10
```

Open two Redis CLI terminals.

In Terminal A:

```redis
GET counter:lab
```

In Terminal B:

```redis
GET counter:lab
```

Both return `10`.

Terminal A executes:

```redis
SET counter:lab 11
```

Terminal B executes:

```redis
SET counter:lab 11
```

Final result:

```redis
GET counter:lab
```

```plaintext
"11"
```

Reset:

```redis
SET counter:lab 10
```

Now execute one increment from each terminal:

```redis
INCR counter:lab
```

The two increments produce a final value of `12`, assuming no additional modifications.

The difference is that `INCR` performs the read-modify-write operation atomically within Redis.

## **Laboratory 6 — Persistence and restart**

**Objective:** Compare ephemeral cache state against persistent Redis state.

Run two configurations separately.

| Configuration A        | Configuration B                                      |
| ---------------------- | ---------------------------------------------------- |
| RDB disabled           | AOF enabled                                          |
| AOF disabled           | Persistent data volume attached                      |
| No recoverable dataset | Recoverable dataset, subject to persistence settings |

For Configuration A:

```bash
docker run --rm \
  --name redis-ephemeral \
  -p 127.0.0.1:6379:6379 \
  redis:7 \
  --save "" \
  --appendonly no
```

For Configuration B:

```bash
docker volume create redis-state-data

docker run --rm \
  --name redis-persistent \
  -p 127.0.0.1:6379:6379 \
  -v redis-state-data:/data \
  redis:7 \
  --appendonly yes \
  --appendfsync everysec
```

Do not run both configurations on the same port at the same time.

Create a synthetic session:

```redis
SET session:recovery-lab CUS-1001 EX 3600
```

For the persistent configuration, allow sufficient time for the configured synchronization behavior and then stop the container cleanly.

Start the same configuration using the same volume.

Inspect:

```redis
GET session:recovery-lab
TTL session:recovery-lab
```

Expected:

- Configuration A loses the key on restart.
- Configuration B may recover it, provided it was persisted, has not expired and the same volume is available.

Repeat using a controlled abrupt termination to investigate the difference between graceful shutdown and crash recovery. An abrupt crash does not guarantee recovery of the most recent write under every configuration.

## **Laboratory 7 — Session-store outage**

**Objective:** Investigate application behavior when remote state is unavailable.

Using the Redis-backed application:

1. Establish a development session.
2. Confirm that session retrieval works.
3. Stop Redis.
4. Send another session-dependent request.
5. Observe request duration and error handling.
6. Restart Redis.
7. Observe recovery behavior.

Record:

| Observation             | Measurement                                     |
| ----------------------- | ----------------------------------------------- |
| Session lookup duration | Actual measured time                            |
| Dependency timeout      | Configured versus observed                      |
| HTTP response status    | Actual response                                 |
| Application log         | Relevant error without credential disclosure    |
| Recovery time           | Time until successful session-dependent request |

For a protected production API, an inability to validate the session must not result in the request being treated as authenticated.

# **18. Software Testing and Result Analysis**

## **18.1. Unit testing session expiration**

Create an xUnit project alongside your standalone session implementation.

```bash
dotnet new xunit -n SessionTests
```

Include or reference the `SessionState` class from Section 15.4.

Example tests:

```csharp
using Xunit;

public sealed class SessionStateTests
{
    private static readonly DateTimeOffset Start =
        DateTimeOffset.Parse(
            "2026-12-28T09:00:00Z");

    private static SessionState CreateSession()
    {
        return new SessionState(
            Start,
            TimeSpan.FromMinutes(15),
            TimeSpan.FromHours(1));
    }

    [Fact]
    public void Session_IsValid_BeforeIdleTimeout()
    {
        var session = CreateSession();

        bool valid = session.ValidateAndTouch(
            Start.AddMinutes(10));

        Assert.True(valid);
    }

    [Fact]
    public void Session_Expires_AtIdleBoundary()
    {
        var session = CreateSession();

        bool valid = session.ValidateAndTouch(
            Start.AddMinutes(15));

        Assert.False(valid);
    }

    [Fact]
    public void Activity_ExtendsIdleDeadline()
    {
        var session = CreateSession();

        Assert.True(
            session.ValidateAndTouch(
                Start.AddMinutes(10)));

        Assert.Equal(
            Start.AddMinutes(25),
            session.ExpiresAt);
    }

    [Fact]
    public void Activity_CannotExceedAbsoluteDeadline()
    {
        var session = CreateSession();

        for (int minute = 10;
             minute < 60;
             minute += 10)
        {
            Assert.True(
                session.ValidateAndTouch(
                    Start.AddMinutes(minute)));
        }

        Assert.Equal(
            Start.AddHours(1),
            session.ExpiresAt);

        Assert.False(
            session.ValidateAndTouch(
                Start.AddHours(1)));
    }

    [Fact]
    public void RevokedSession_IsRejected()
    {
        var session = CreateSession();

        session.Revoke();

        Assert.False(
            session.ValidateAndTouch(
                Start.AddMinutes(1)));
    }

    [Fact]
    public void StaleActivity_DoesNotMoveLastActivityBack()
    {
        var session = CreateSession();

        Assert.True(
            session.ValidateAndTouch(
                Start.AddMinutes(10)));

        Assert.True(
            session.ValidateAndTouch(
                Start.AddMinutes(5)));

        Assert.Equal(
            Start.AddMinutes(25),
            session.ExpiresAt);
    }
}
```

Execute locally:

```bash
dotnet test
```

Using explicit timestamps eliminates the need for tests to wait for actual expiration intervals.

## **18.2. Integration testing matrix**

| Test                                                | Expected behavior                                                |
| --------------------------------------------------- | ---------------------------------------------------------------- |
| Create session and retrieve from another instance   | Shared session is available                                      |
| Restart application instance                        | External state remains available                                 |
| Expire Redis key                                    | Session is rejected or treated as missing                        |
| Revoke active session                               | Future validations fail                                          |
| Overwrite Redis key                                 | TTL policy is preserved or intentionally reapplied               |
| Redis connection failure                            | Bounded timeout and controlled failure                           |
| Concurrent update                                   | No prohibited lost update                                        |
| Data Protection key mismatch                        | Cookie cannot establish the expected session                     |
| Invalid JWT signature                               | Authentication rejected                                          |
| Incorrect JWT audience                              | Authentication rejected                                          |
| Expired JWT                                         | Authentication rejected, subject to configured clock-skew policy |
| Valid identity accessing another customer's account | Resource authorization rejected                                  |

## **18.3. Actual execution results**

The execution environment available for this lesson did not contain the .NET SDK or a Redis server. Therefore, I executed a standalone Python model of the session timeout and concurrency rules.

The following results were actually observed:

# **8/8 tests passed**

Idle expiration boundary

Passed

Sliding expiration

Passed

Absolute expiration cap

Passed

Session revocation

Passed

Expired-session resurrection rejection

Passed

Out-of-order activity timestamp

Passed

Lost-update behavior

Passed

Version-based conflict rejection

Passed

The underlying model used the same effective-expiration formula:

```python
def deadline(self):
    return min(
        self.created + 3600,
        self.last + 900
    )
```

The actual execution summary was:

```plaintext
Ran 8 tests

OK
```

The lost-update test deliberately verified that two non-atomic writes can produce an incorrect final count. Passing that test means the model reproduced the anomaly, not that the non-atomic implementation was correct.

### **Verification status**

| Implementation                        | Status                               |
| ------------------------------------- | ------------------------------------ |
| Mathematical session expiration model | Executed and verified                |
| Revocation behavior model             | Executed and verified                |
| Lost-update simulation                | Executed and verified                |
| Version-based conflict model          | Executed and verified                |
| C# unit tests                         | Provided, not executed               |
| ASP.NET Core session application      | Provided, not executed               |
| Redis Lua script                      | Provided, not executed against Redis |
| Multi-instance session tests          | Proposed laboratory                  |
| Redis failover and persistence tests  | Proposed laboratory                  |
| Production banking architecture       | Conceptual design                    |

The model tests do not establish that the proposed C# or Redis implementations are production-ready, nor do they verify real concurrent execution or distributed failover behavior.

# **19. Engineering Best Practices, Anti-patterns and Limitations**

## **19.1. Best practices**

| Practice                                                | Reason                                       |
| ------------------------------------------------------- | -------------------------------------------- |
| Explicitly identify state ownership                     | Prevents conflicting sources of truth        |
| Externalize required conversational state               | Supports application instance replacement    |
| Keep session payloads small                             | Reduces memory and network overhead          |
| Separate sessions from business persistence             | Prevents financial data loss                 |
| Enforce idle and absolute expiration                    | Bounds session lifetime                      |
| Validate credentials server-side                        | Prevents trusting manipulated client state   |
| Use cryptographically random identifiers                | Reduces guessing and collision risk          |
| Rotate session credentials at authentication boundaries | Reduces fixation risk                        |
| Use atomic state updates                                | Prevents concurrent update anomalies         |
| Design explicit revocation semantics                    | Limits reuse of invalid credentials          |
| Separate expiration from eviction                       | Prevents incorrect availability assumptions  |
| Share required key material securely                    | Supports compatible multi-instance operation |
| Monitor state-store capacity and failures               | Detects emerging reliability problems        |
| Design state reconstruction explicitly                  | Reduces failure recovery time                |
| Minimize sensitive data                                 | Reduces exposure and storage cost            |

## **19.2. Common anti-patterns**

### **Anti-pattern 1: Keeping the entire customer profile in a session**

```json
{
  "customer": {
    "personalInformation": "...",
    "accounts": [],
    "transactions": [],
    "loans": [],
    "riskProfile": {}
  }
}
```

Problems:

- Large session payloads.
- Stale data.
- High memory consumption.
- Duplication of sensitive information.
- Expensive serialization.
- Difficult invalidation.

Prefer small identifiers and minimal necessary context.

### **Anti-pattern 2: Maintaining account balances in session state**

```csharp
context.Session.SetString(
    "Balance",
    "10000.00");
```

This may be acceptable only as an explicitly non-authoritative display cache under appropriate controls.

It must not be used as the source for approving withdrawals or transfers.

### **Anti-pattern 3: Assuming singleton means globally shared**

```csharp
builder.Services.AddSingleton<SessionManager>();
```

Singleton means one instance for the associated dependency injection container, not one instance for the entire distributed deployment.

### **Anti-pattern 4: Sliding expiration without an absolute limit**

A continuously active session can otherwise remain usable indefinitely.

### **Anti-pattern 5: Assuming logout means deleting a cookie**

```plaintext
Remove browser cookie.
Return successful logout.
```

This leaves any other copy of the original credential unaffected unless the server invalidates it or enforces another revocation mechanism.

### **Anti-pattern 6: Trusting decoded JWT claims without validation**

```csharp
// Parsing does not prove authenticity.
var token = handler.ReadJwtToken(rawToken);
```

Decoding is not authentication.

### **Anti-pattern 7: Reading security-sensitive revocation state from stale replicas**

A stale replica may incorrectly report that a revoked session is active.

### **Anti-pattern 8: Recreating missing sessions automatically as previously authenticated**

```plaintext
Session not found.
Use customer ID provided by client.
Recreate authenticated session.
```

This would bypass authentication.

### **Anti-pattern 9: Storing session identifiers in logs**

```plaintext
User session token = ...
```

Use an internal correlation identifier or appropriately protected representation instead of the raw credential.

### **Anti-pattern 10: Treating a successful Redis write as a financial durability guarantee**

A Redis write acknowledgment does not establish that a banking ledger transaction is durable across the required failure scenarios.

### **Anti-pattern 11: Adding automatic retries without considering side effects**

If a session mutation times out, the client may not know whether the mutation succeeded.

A blind retry could create duplicate effects or extend a lifetime incorrectly.

Use idempotent operations and resolve uncertain outcomes explicitly.

## **19.3. Architectural decision framework**

When deciding where a state item belongs, use the following process.

\#chatgpt-mermaid-\_r_828\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_828\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_828\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_828\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_828\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_828\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_828\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_828\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_828\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_828\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_828\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_828\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_828\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_828\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_828\_ p{margin:0;}#chatgpt-mermaid-\_r_828\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_828\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_828\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_828\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_828\_ .label text,#chatgpt-mermaid-\_r_828\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_828\_ .node rect,#chatgpt-mermaid-\_r_828\_ .node circle,#chatgpt-mermaid-\_r_828\_ .node ellipse,#chatgpt-mermaid-\_r_828\_ .node polygon,#chatgpt-mermaid-\_r_828\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_828\_ .rough-node .label text,#chatgpt-mermaid-\_r_828\_ .node .label text,#chatgpt-mermaid-\_r_828\_ .image-shape .label,#chatgpt-mermaid-\_r_828\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_828\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_828\_ .rough-node .label,#chatgpt-mermaid-\_r_828\_ .node .label,#chatgpt-mermaid-\_r_828\_ .image-shape .label,#chatgpt-mermaid-\_r_828\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_828\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_828\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_828\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_828\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_828\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_828\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_828\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_828\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_828\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_828\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_828\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_828\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_828\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_828\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_828\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_828\_ .icon-shape,#chatgpt-mermaid-\_r_828\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_828\_ .icon-shape p,#chatgpt-mermaid-\_r_828\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_828\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_828\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_828\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_828\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_828\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_828\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_828\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_828\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_828\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_828\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_828\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_828\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_828\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_828\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_828\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_828\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_828\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_828\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_828\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_828\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_828\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_828\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_828\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_828\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_828\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_828\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_828\_ .node rect,#chatgpt-mermaid-\_r_828\_ .node circle,#chatgpt-mermaid-\_r_828\_ .node ellipse,#chatgpt-mermaid-\_r_828\_ .node polygon,#chatgpt-mermaid-\_r_828\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_828\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_828\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_828\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_828\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_828\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Identify stateAuthoritative business data?Durable transactional storeMust survive applicationrestart?Required across applicationinstances?Local process memoryShared transient storeCan state be reconstructed?Cache or recoverableprojectionDurable state storageDefine consistency andrecoveryDefine ownership, securityand lifecycleYesNoNoNoYesYesYesNo

The final decision should consider:

1. Who owns the state?
2. What is the expected lifetime?
3. Which components require it?
4. What happens if it is lost?
5. Can it be reconstructed?
6. How consistent must it be?
7. How frequently does it change?
8. What security controls apply?
9. What are the expected capacity requirements?
10. What failure scenarios must it survive?
11. How is it invalidated or deleted?
12. How is it versioned across application deployments?

# **20. Summary, References and Next Lesson**

## **20.1. Consolidated engineering knowledge**

| Concept                   | Fundamental understanding                                          |
| ------------------------- | ------------------------------------------------------------------ |
| State                     | Information representing a system's condition                      |
| State transition          | A valid change from one state to another                           |
| Stateful component        | Depends on previously retained state                               |
| Stateless application     | Does not require local conversational state from previous requests |
| Connection state          | State associated with network communication                        |
| Request state             | Context associated with a single request                           |
| Session state             | Context retained across logical interactions                       |
| Business state            | Authoritative condition of business entities                       |
| Transient state           | State whose loss can be tolerated within defined boundaries        |
| Durable state             | State designed to survive specified failures                       |
| State ownership           | Authority responsible for state correctness                        |
| Cookie                    | Browser-managed value transport mechanism                          |
| Session identifier        | Reference to a logical session                                     |
| JWT                       | Standardized token representation                                  |
| Access token              | Credential used for protected resource access                      |
| Refresh token             | Credential used to obtain replacement access tokens                |
| Sliding expiration        | Extends a lifetime based on accepted activity                      |
| Absolute expiration       | Caps the maximum lifetime                                          |
| Revocation                | Invalidates a previously issued credential or session              |
| Session affinity          | Routes related requests to a backend instance                      |
| Distributed session store | Makes session data accessible to multiple application instances    |
| Optimistic concurrency    | Detects conflicting updates using versions                         |
| State reconstruction      | Rebuilds state from authoritative information                      |
| Persistence               | Maintains information across specified failure boundaries          |

## **20.2. Master formula reference**

| Concept                           | Formula                                 |
| --------------------------------- | --------------------------------------- |
| State transition                  | \\(S\_{t+1}=F(S_t,I_t)\\)               |
| Effective session expiration      | \\(E=\min(T_a+D_i,T_c+D_a)\\)           |
| Remaining session lifetime        | \\(TTL=\max(0,E-t)\\)                   |
| Session identifier space          | \\(N=2^b\\)                             |
| Approximate collision probability | \\(P\approx n(n-1)/2^{b+1}\\)           |
| Average retained sessions         | \\(L=\lambda W\\)                       |
| Primary session memory            | \\(M=N(B\_{payload}+B\_{overhead})\\)   |
| Provisioned replicated memory     | \\(M_p=MC/U\\)                          |
| Session bandwidth                 | \\(B=\lambda\times B\_{payload}\\)      |
| Required application instances    | \\(N=\lceil\lambda/C\_{target}\rceil\\) |
| Session operation amplification   | \\(A_s=Operations/Requests\\)           |
| Independent serial availability   | \\(A=\prod_i A_i\\)                     |
| State version check               | \\(V\_{current}=V\_{expected}\\)        |

## **20.3. Most important architecture principles**

**Stateless compute does not mean stateless business systems.**

Business state belongs in authoritative state stores rather than disposable request handlers.

**Session lifetime, request lifetime and connection lifetime are independent.**

A disconnected client may still have an active session.

**Authentication state is not business authorization.**

A valid session alone cannot establish that a customer may execute a particular payment.

**Replication, persistence and consistency are separate properties.**

Additional copies of state do not automatically guarantee zero data loss or immediate consistency.

**Design for state loss and reconstruction.**

Disposable state should be recoverable or safely discarded. Critical business state must survive its defined failure scenarios.

## **20.4. Recommended textbook references**

[Designing Data-Intensive Applications (English, Martin Kleppmann, 2017) - Galaxus](https://images.openai.com/static-rsc-4/N-VE5_Bhk3Ihc9Lz2W2sCSoBbQqZL3ZgG401VBbqIUqNFDYiKdRwUin92C73Gry6v7bQz6tMhkviyb_pKSn1_LRLYLOrf3Y03bNdfkHKUutFvWY4vBdulPSC0S-1yFE4zDhLcGULjg5QE-KJKF87D3uChuVzIr7XjSHwX6auf98?purpose=inline)

**Designing Data-Intensive Applications**

Martin Kleppmann

Relevant topics: storage and retrieval, replication, transactions, consistency, distributed systems and state reconstruction.

[Designing Distributed Systems (2nd ed.) by Brendan Burns (ebook)](https://images.openai.com/static-rsc-4/zMOZ9iD-NZ7hpe3VKEeyE3lTQSIx0PEYt-OVIoNbn1-0in4pW9GKBZ5ZxFq2Cb-fB7mn_yFq-MYiA_YRAdor8gJDGI78OF-yhGoA71tLS7nt87Tp32W-yBDloEOel9THJqOnoGsBcYqCmM66YUv6HOu1onELFtA7-NA0dDw-fkM?purpose=inline)

**Designing Distributed Systems**

Brendan Burns

Relevant topics: replicated services, sharding, distributed application patterns and state externalization.

[Distributed Systems 4th Edition by Maarten van Steen – BooksNbooks](https://images.openai.com/static-rsc-4/isC4cJgcfvGD3dkILO5INcP4VY64W4dUVZFaYmOcDMTdg4vWhujbsINMPYoU1Uy8tBU-cPiQAMQ1NAFgRSHqzlHErn7KfCQhrKJxc92d0kBgJMXiebXdTC3w6QExoPVSZVa3RHCaFIctni_MelDZ53n4lbdVPwPwWliFe91sgIg?purpose=inline)

**Distributed Systems**

Maarten van Steen and Andrew S. Tanenbaum

Relevant topics: processes, communication, naming, coordination, replication, consistency and fault tolerance.

[API Security in Action - Neil Madden](https://images.openai.com/static-rsc-4/m87z_w48xhohF690PGjMqD2WLahxzpkuKLSQRlfPWuNgBlFi5X2WXOlPz6dG2brnmJhMUqMAvjmbg_bMSHNOhcJpn2OE19LXdVuZTOZ4DgJ91BtH5daCGmx5InZxK6BftTeeaTsMwtCmfwZit0AucayQOQ5pXHN-R0731TsQ37Q?purpose=inline)

**API Security in Action**

Neil Madden

Relevant topics: authentication, authorization, protected tokens, sessions and API security.

[Book: Release it! (second edition) | BitBox](https://images.openai.com/static-rsc-4/kL3aIw-kxy8o_9Ln6x7Bb86j2Lktsc3EhnJeeieFAu1Q5xUEIABd6Ts9-InAHvRLGjw-geipG_TV1fPf35s06YrW3hfpDti-mIIZu_p1F7C1r4OwmOgN4uEvLZSJufYg5mwnLU8OfEi5dvQFyo7ysD07X4gzL2oKV0Oz0Flj4VA?purpose=inline)

**Release It!**

Michael T. Nygard

Relevant topics: stability, resource exhaustion, failure modes, dependencies and production resilience.

Additional references from the broader roadmap:

- *Fundamentals of Software Architecture* — Mark Richards and Neal Ford.
- *System Design Interview – An Insider's Guide* — Alex Xu.
- *Database Internals* — Alex Petrov.
- *Designing Event-Driven Systems* — Ben Stopford.
- *Enterprise Integration Patterns* — Gregor Hohpe and Bobby Woolf.
- *Site Reliability Engineering* — Google SRE authors.

## **20.5. Official technical references**

| Reference                                                                                                                                         | Relevant material                                                    |
| ------------------------------------------------------------------------------------------------------------------------------------------------- | -------------------------------------------------------------------- |
| [Microsoft — ASP.NET Core State Management](https://learn.microsoft.com/en-us/aspnet/core/fundamentals/app-state?utm_source=chatgpt.com)          | Session middleware, request state, expiration and concurrent updates |
| [Microsoft — Host ASP.NET Core in a Web Farm](https://learn.microsoft.com/en-us/aspnet/core/host-and-deploy/web-farm?utm_source=chatgpt.com)      | Distributed caches and shared cryptographic key management           |
| [Redis — Expiration](https://redis.io/docs/latest/commands/expire/?utm_source=chatgpt.com)                                                        | Key lifetime and expiration behavior                                 |
| [Redis — Replication](https://redis.io/docs/latest/operate/oss_and_stack/management/replication/?utm_source=chatgpt.com)                          | Replication, synchronization and failover limitations                |
| [Redis — Persistence](https://redis.io/docs/latest/operate/oss_and_stack/management/persistence/?utm_source=chatgpt.com)                          | RDB, AOF and data recovery                                           |
| [RFC 7519](https://www.rfc-editor.org/rfc/rfc7519.html?utm_source=chatgpt.com)                                                                    | JSON Web Token specification                                         |
| [RFC 8725](https://www.rfc-editor.org/rfc/rfc8725.html?utm_source=chatgpt.com)                                                                    | JWT security best practices                                          |
| [RFC 9700](https://www.rfc-editor.org/rfc/rfc9700.html?utm_source=chatgpt.com)                                                                    | OAuth 2.0 security best current practice                             |
| [OWASP Session Management Cheat Sheet](https://cheatsheetseries.owasp.org/cheatsheets/Session_Management_Cheat_Sheet.html?utm_source=chatgpt.com) | Session identifiers, expiration, invalidation and security           |

## **20.6. Next lesson**

### **Lesson 007 — Correctness, Invariants and Contracts (Preconditions and Postconditions)**

Lesson 006 established how systems represent, maintain, modify and recover state.

Lesson 007 will establish how we prove that those modifications are permitted and preserve the correctness of the system.

We will explore:

- Functional correctness.
- System invariants.
- Business invariants.
- Preconditions and postconditions.
- Design by Contract.
- Safety and liveness properties.
- Partial and total correctness.
- Formal logic and predicates.
- State transition correctness.
- Concurrent correctness.
- Financial conservation invariants.
- Idempotency.
- Error handling and contract violations.
- Property-based testing.
- Model-based testing.
- Correctness under partial failures.

**Prompt for the next lesson:**

Start Lesson 007 — Correctness, Invariants and Contracts (Preconditions and Postconditions).

Follow our System Design Engineering Master Roadmap and established 20-section learning standard.

Teach me in full technical detail, including functional correctness, system invariants, business invariants, mathematical logic, predicates, preconditions, postconditions, Design by Contract, Hoare logic, partial and total correctness, safety properties, liveness properties, state transition correctness, finite state machines, concurrent correctness, race conditions, atomicity, idempotency, contract violations, defensive programming, financial conservation invariants, double-entry accounting invariants, transaction correctness, failure scenarios, formal specifications, property-based testing, model-based testing, internal architecture diagrams, C#/.NET implementations, enterprise banking scenarios and practical laboratories.

No introductory metadata card, cumulative engineering project, ZIP files or knowledge assessment.

&#x20;Copy promptStart Lesson 007&#x20;
