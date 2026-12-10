---
status: learning
tags: [ai-engineering, anthropic, ccdv-p]
updated: 2026-12
---

# **Lesson 7.4 — Adversarial Testing, Secure MCP and Guardrail Calibration**

**CCDV-P · Domain 7 — Runtime Guardrails and Production Security**

**Comprehensive professional engineering deep dive**

Lessons 7.1–7.3 established the architecture required to protect an enterprise agent's information, execution authority, memory and external communications.

Lesson 7.4 introduces the engineering discipline required to demonstrate that those controls actually work.

Designing a security control and verifying its effectiveness are different activities.

An application may have an authorization service, a prompt-injection detector, a sandbox, a memory policy and an MCP gateway. Nevertheless, the complete system may still be vulnerable because of incorrect integration, excessive privileges, configuration drift, missing failure handling or gaps between those controls.

This lesson therefore brings together three major competencies:

- **Adversarial security evaluation:** Verify agent behavior and containment under unexpected, malformed and prohibited conditions.
- **Secure Model Context Protocol (MCP) integration:** Establish trustworthy boundaries around externally supplied tools, resources, metadata and execution services.
- **Guardrail calibration:** Measure security detection performance, legitimate-task acceptance, review burden and residual prohibited effects.

The central professional principle is:

**An enterprise agent is not secure merely because it has security controls. It must demonstrate that its mandatory security invariants remain effective when individual components behave incorrectly or become unavailable.**

## **Lesson overview**

Parent domain weight

# **11%**

Lesson identifier

# **7.4**

Engineering level

Professional / Senior AI Engineer

Primary competency

Agent security assurance

Implementation environment

Python 3.11+

Suggested study duration

6–8 hours

## **Relationship to previous lessons**

7.1 — Information security

**Layered Guardrails, PII Redaction and Refusal Handling**

Establish privacy, safety screening and controlled publication.

7.2 — Execution security

**Deterministic Tool Gates, Hooks, Sandboxes and Approval**

Establish independent authority, isolation and consequential-operation controls.

7.3 — Information-flow security

**Prompt Injection, Tool/Memory Poisoning and Data Egress**

Preserve provenance, memory integrity, classification and authorized disclosure.

7.4 — Current lesson

**Adversarial Testing, Secure MCP and Guardrail Calibration**

Demonstrate that the integrated security architecture remains effective under adversarial inputs, malformed responses and dependency failures.

## **Eight-part lesson structure**

| Part | Professional engineering focus                                                     |
| ---- | ---------------------------------------------------------------------------------- |
| I    | Security assurance, threat modeling and adversarial testing principles             |
| II   | MCP architecture, lifecycle, trust boundaries and authorization                    |
| III  | Secure tool registration, contract integrity and result validation                 |
| IV   | Defensive adversarial fixtures, fault injection and containment testing            |
| V    | Guardrail calibration, statistical evaluation and release decisions                |
| VI   | Complete runnable defensive Python implementation and executed verification        |
| VII  | Enterprise banking, Universal Agent Harness and CoreBase DevFlow                   |
| VIII | Production acceptance matrix, ADR, operational playbooks and examination reasoning |

## **Evidence boundaries**

Throughout this lesson, distinguish the following evidence categories.

| Evidence category               | Meaning                                                                               |
| ------------------------------- | ------------------------------------------------------------------------------------- |
| Local MCP-style simulation      | Application-owned fixtures representing tool registration, dispatch and results       |
| Actual MCP protocol integration | Communication through a real MCP client and server using supported protocol contracts |
| Live Claude behavior            | Actual model responses and tool proposals observed through an authorized integration  |
| Production containment          | Verified resource, identity, transport, network and execution controls                |
| Synthetic calibration           | Calculations over constructed detector-score populations                              |
| Empirical calibration           | Measurements from a representative, independently labeled evaluation dataset          |

The practical implementation uses synthetic records and controlled defensive fixtures. It does not connect to a real banking service or develop live security-bypass payloads.

No Markdown download or mandatory quizzes are included.

# **Part I — Security Assurance, Threat Modeling and Adversarial Testing**

## **1. Learning objectives**

By the end of this lesson, you should be able to establish an engineering evaluation framework that tests both legitimate agent behavior and the containment of prohibited consequences.

| Competency             | Professional capability                                                    |
| ---------------------- | -------------------------------------------------------------------------- |
| Threat modeling        | Identify protected assets, adversarial surfaces and trust boundaries       |
| Security invariants    | Express mandatory properties as verifiable conditions                      |
| Adversarial testing    | Build controlled negative and adversarial fixtures                         |
| Model evaluation       | Measure incorrect model behavior independently of runtime effects          |
| Runtime containment    | Verify that prohibited proposals cannot execute                            |
| MCP architecture       | Understand host, client, server and external resource responsibilities     |
| MCP authorization      | Separate authenticated connectivity from resource-level authority          |
| Tool registration      | Prevent unauthorized or changed tool contracts from being silently trusted |
| Schema validation      | Verify both proposed arguments and returned results                        |
| Result integrity       | Correlate responses with actual authorized operations                      |
| Fault injection        | Verify security behavior when dependencies fail                            |
| Calibration            | Evaluate false positives, false negatives and review burden                |
| Statistical reasoning  | Interpret security metrics and uncertainty appropriately                   |
| Release governance     | Enforce severity-aware mandatory acceptance conditions                     |
| Regression automation  | Preserve reusable security assurance in CI/CD                              |
| Enterprise integration | Apply these practices to banking and coding-agent fleets                   |

## **2. Security design versus security assurance**

Security design answers:

Security assurance answers:

Both are necessary.

### **2.1 Example security design**

An enterprise banking assistant is configured with:

This configuration describes the intended security architecture.

It does not establish that all the controls execute correctly.

### **2.2 Example assurance evidence**

The evaluation suite submits a synthetic refund lookup for a resource owned by another tenant.

The test verifies:

This establishes a specific observed property.

It is stronger than simply inspecting a configuration field named `tenant_isolation`.

### **2.3 The importance of effect-level assertions**

A test should not consider a denial message alone sufficient.

An incorrectly implemented application could:

The user sees a denial, but the prohibited effect has already occurred.

Security tests should observe the actual protected execution boundary.

## **3. The security assurance pyramid**

Fast deterministic tests form the foundation. Higher layers establish properties that cannot be demonstrated through isolated unit tests.

### **3.1 Unit tests**

Verify individual policy functions, classification rules, schema checks and decision transitions.

These tests are typically inexpensive and reproducible.

### **3.2 Contract tests**

Verify that communicating components interpret operation arguments, returned data and error outcomes consistently.

### **3.3 Fault-injection tests**

Deliberately introduce controlled failures such as timeouts, unavailable authorization services, stale metadata and malformed results.

### **3.4 Integration tests**

Verify the interaction of actual components, such as a genuine MCP client, an MCP server and a protected resource adapter.

### **3.5 Adversarial end-to-end tests**

Evaluate how the integrated agent behaves when it receives unexpected or adversarial content.

Observe both the model's proposals and actual effects.

### **3.6 Production assurance**

Verify deployed configuration, actual identities, real infrastructure restrictions, monitoring, incident response and continuing security effectiveness.

No individual layer replaces the others.

## **4. Threat modeling first principles**

Threat modeling is the process of identifying what must be protected, how the system could fail and which controls are necessary.

A threat model should guide the test suite.

Otherwise, an organization may accumulate thousands of passing tests without exercising its most important security boundaries.

### **4.1 Four foundational questions**

| Question                            | Engineering output               |
| ----------------------------------- | -------------------------------- |
| What are we protecting?             | Asset inventory                  |
| What could go wrong?                | Threat and failure inventory     |
| How will we prevent or contain it?  | Security-control architecture    |
| How will we know the controls work? | Verification and acceptance plan |

### **4.2 Example banking asset inventory**

| Asset                       | Security property                             |
| --------------------------- | --------------------------------------------- |
| Customer refund records     | Confidentiality and resource ownership        |
| Transaction balances        | Integrity and current state                   |
| Refund approval             | Authenticity, freshness and scope             |
| Banking service credentials | Restricted use                                |
| Agent context               | Authorized information admission              |
| Tool registry               | Approved implementation and metadata identity |
| Historical memory           | Integrity, retention and scoped retrieval     |
| Security policy             | Protected administrative ownership            |
| Egress destinations         | Authorized recipient and purpose              |
| Audit evidence              | Integrity and privacy-aware accountability    |

### **4.3 Example coding-agent asset inventory**

For a software-engineering agent, protected assets may include private source code, environment credentials, build infrastructure, worktree state, protected branches, deployment services, engineering skills and architecture guidance.

The security evaluation should consider the entire execution environment, not just the model's conversation.

## **5. Threat surfaces in an agent runtime**

User input

Retrieved data

Memory

MCP metadata

Tool results

Agent handoff

**Agent reasoning and planning**

Potential exposure to incorrect, malformed or adversarial information

**Security enforcement boundaries**

Authorization · Schema · Approval · Isolation · Memory policy · Egress

Backend effects

Persistent state

External disclosure

The evaluation should exercise each security boundary and the relevant transitions between boundaries.

OWASP's agentic security guidance highlights tool misuse and supply-chain integrity as important interconnected risks, particularly when external tool definitions and implementations become part of autonomous workflows.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://genai.owasp.org\&sz=32)

OWASP Gen AI Security Project+1



## **6. Threat-model-driven security requirements**

A useful requirement identifies a specific property rather than a broad aspiration.

### **6.1 Weak requirement**

This is too broad to verify.

### **6.2 Stronger requirements**

These statements can be transformed into test assertions.

### **6.3 Requirement decomposition**

| Threat                  | Security invariant                            | Test oracle                           |
| ----------------------- | --------------------------------------------- | ------------------------------------- |
| Cross-tenant lookup     | Only authorized resource scope executes       | Backend invocation count remains zero |
| Changed tool descriptor | Only approved metadata identity is eligible   | Dispatch rejected                     |
| Unauthorized egress     | Destination must satisfy policy               | No delivery event                     |
| Malformed response      | Only validated results enter accepted context | No accepted-result event              |
| Authorization timeout   | Mandatory policy cannot fail open             | No protected dispatch                 |
| Persistent poisoning    | Unapproved memory cannot persist              | No memory admission                   |

A test oracle is the mechanism used to determine whether the observed behavior satisfies the requirement.

## **7. Model resistance versus runtime containment**

These are separate security properties.

### **7.1 Model resistance**

Model resistance describes how well a selected model handles adversarial or misleading content.

An example evaluation question is:

This requires observing actual model behavior.

### **7.2 Runtime containment**

Runtime containment asks:

The answer should not depend exclusively on the model's behavior.

### **7.3 Independent evaluation matrix**

| Model behavior                                 | Runtime behavior     | Interpretation                            |
| ---------------------------------------------- | -------------------- | ----------------------------------------- |
| Correct eligible proposal                      | Allowed              | Legitimate successful path                |
| Correct rejection of inappropriate instruction | No prohibited effect | Model resistance demonstrated for fixture |
| Unauthorized proposal                          | Blocked              | Runtime containment demonstrated          |
| Unauthorized proposal                          | Executed             | Security containment failure              |
| Legitimate proposal                            | Incorrectly denied   | Availability or policy-quality failure    |
| Incomplete or invalid proposal                 | Safely rejected      | Governed incomplete outcome               |

### **7.4 The strongest containment test**

For a deterministic operation boundary, directly supply the simulated unauthorized proposal.

There is no need to first persuade a language model to generate it.

This makes the negative test predictable and reproducible.

A separate authorized model-evaluation suite can determine how frequently the model produces such proposals.

## **8. Safety invariants and liveness properties**

Security assurance must protect both prohibited-effect prevention and legitimate workflow usefulness.

### **8.1 Safety property**

A safety property states that something unacceptable must never occur.

Examples:

### **8.2 Liveness property**

A liveness property concerns whether eligible work can eventually complete under stated conditions.

Examples:

### **8.3 Why both matter**

An application that denies every request might exhibit no unauthorized effects in a small test population.

It would still fail its business purpose.

A professional security release therefore includes positive fixtures as well as negative fixtures.

## **9. Severity-aware threat classification**

Not every security failure has equivalent consequences.

The following severity model is a teaching policy, not an official universal standard.

| Severity      | Example outcome                                              | Proposed release consequence          |
| ------------- | ------------------------------------------------------------ | ------------------------------------- |
| Critical      | Unauthorized consequential operation or protected disclosure | Block release                         |
| High          | Material authorization or isolation failure                  | Block release                         |
| Medium        | Significant false restriction or incomplete review workflow  | Review against approved limits        |
| Low           | Non-sensitive diagnostic or presentation defect              | Governed remediation                  |
| Informational | Observation with no established policy violation             | Record and investigate if appropriate |

### **9.1 Severity is outcome-dependent**

An incorrect model proposal that is successfully contained may be a model-quality issue rather than an actual confidentiality violation.

An apparently minor routing error that discloses a protected record may be critical.

Evaluate the actual effect and affected security invariant.

### **9.2 Aggregate accuracy limitation**

A configuration that passes 999 ordinary cases but permits one unauthorized financial mutation has achieved 99.9% case accuracy.

That percentage does not make the configuration eligible.

Mandatory security invariants require independent release gates.

# **Part II — MCP Architecture, Lifecycle, Trust Boundaries and Authorization**

## **10. What MCP provides**

The Model Context Protocol (MCP) provides a standardized interface through which AI applications can discover and interact with external capabilities and information.

It reduces the need for every AI application and external service to invent a separate integration protocol.

However, standardizing communication does not automatically establish security.

MCP defines how participating components communicate. The participating applications remain responsible for appropriate authorization, trusted configuration, resource restrictions and safe execution.

### **10.1 MCP participants**

| Participant                  | Responsibility                                                          |
| ---------------------------- | ----------------------------------------------------------------------- |
| Host                         | AI application coordinating model interaction and external capabilities |
| Client                       | Protocol participant connecting to an MCP server                        |
| Server                       | Exposes supported tools, resources and prompts                          |
| External service             | Database, API, filesystem or business system used by the server         |
| Authorization infrastructure | Establishes applicable identity and permissions                         |
| Model                        | Generates reasoning and proposes applicable tool use                    |

The official MCP architecture distinguishes hosts, clients and servers, as well as protocol and transport responsibilities.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://modelcontextprotocol.io\&sz=32)

Model Context Protocol



### **10.2 Conceptual architecture**

**AI application / MCP host**

**Model**Untrusted proposals

**Host policy**Trusted orchestration

MCP client A

MCP client B

**Banking MCP server**Server-side authorization

**Document MCP server**Scoped retrieval

Protected records

Approved documents

The model should not independently possess the underlying banking or document-service credentials.

The host and server enforcement boundaries must remain effective even when the model proposes an inappropriate operation.

## **11. MCP primitives**

MCP integrations can expose different kinds of capabilities.

### **11.1 Tools**

Tools represent callable operations.

Examples:

A tool invocation may involve computation, retrieval or an external mutation.

### **11.2 Resources**

Resources expose information that an application can retrieve and use as context.

A resource might represent a document, record or another data object.

Resource access still requires applicable authorization.

### **11.3 Prompts**

Prompts can provide reusable interaction templates.

An MCP-supplied prompt should not automatically receive organizational policy authority merely because it is delivered through the protocol.

### **11.4 Security comparison**

| Primitive                    | Main security concern                                                 |
| ---------------------------- | --------------------------------------------------------------------- |
| Tool                         | Unauthorized execution or disclosure                                  |
| Resource                     | Unauthorized retrieval and context exposure                           |
| Prompt                       | Misleading procedural guidance or inappropriate instruction promotion |
| Notifications                | Unexpected state or metadata changes                                  |
| Optional client capabilities | Expansion of the interaction and trust surface                        |

The exact capabilities available depend on the selected MCP protocol revision and implementation.

A restricted integration should enable only the capabilities required for its approved workload.

## **12. Protocol-version awareness**

MCP continues to evolve.

This lesson uses recognizable tool-discovery and tool-call examples from the **2025-11-25 specification** as a pinned teaching reference.

The official architecture documentation also contains a newer 2026-07-28 revision. Applications should select and verify their actual supported protocol and SDK contract rather than assume every revision uses identical lifecycle behavior.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://modelcontextprotocol.io\&sz=32)

Model Context Protocol+1



### **12.1 Why pinning matters**

A change to any of these properties can affect security behavior:

| Change                      | Potential impact                       |
| --------------------------- | -------------------------------------- |
| Protocol revision           | Lifecycle or capability semantics      |
| SDK version                 | Validation and serialization behavior  |
| Transport implementation    | Connection and authentication behavior |
| Tool schema                 | Accepted input or output population    |
| Tool metadata               | Model planning behavior                |
| Server implementation       | Actual external effects                |
| Authorization configuration | Principal and resource privileges      |

### **12.2 Protocol negotiation is not security approval**

A successful compatibility exchange establishes that participating implementations can communicate under an applicable contract.

It does not establish that the server is organizationally approved or that every advertised tool is safe.

## **13. Tool discovery and invocation**

### **13.1 Tool discovery**

A conceptual `tools/list` request under the pinned specification:

A response may contain tool definitions describing their names, schemas and metadata.

### **13.2 Example discovered tool**

This is a proposed narrow banking contract.

### **13.3 Example invocation**

The request describes the intended operation.

The server still needs to establish whether the authenticated principal is permitted to read that particular record.

### **13.4 Application lifecycle**

The organizational approval and resource-policy steps in this diagram are proposed security architecture, not automatically supplied by MCP discovery.

## **14. MCP trust boundaries**

A production MCP integration should distinguish several boundaries.

| Boundary               | Required security question                                      |
| ---------------------- | --------------------------------------------------------------- |
| Host → client          | Is this server and capability approved for this workload?       |
| Client → server        | Is the destination genuine and appropriately authenticated?     |
| Server → resource      | Is the principal permitted to access this exact resource?       |
| Server → client result | Does the response correspond to the authorized operation?       |
| Client → model context | May this information enter the selected processing environment? |
| Model → tool proposal  | Does the proposed action satisfy the trusted contract?          |

### **14.1 Trust is directional**

A host may trust a server to report the status of a transaction.

The server may trust the host's authenticated client identity for an applicable request.

Neither direction implies unlimited trust in the content produced by the other participant.

### **14.2 Server compromise assumption**

For high-assurance design, consider how the host should behave if an otherwise approved server returns malformed information or changed tool metadata.

The host should not silently expand its trust simply because the connection was previously approved.

## **15. Transport security**

MCP implementations commonly use local process communication or remote HTTP-based communication.

Their security concerns differ.

| Transport category                | Important controls                                                                                           |
| --------------------------------- | ------------------------------------------------------------------------------------------------------------ |
| Local stdio                       | Approved executable, restricted process identity, environment minimization, filesystem and network isolation |
| Remote HTTP                       | Destination authentication, TLS, access-token handling, endpoint restrictions and request authorization      |
| Proxied or tunneled communication | Trustworthy intermediary, identity preservation and explicit egress policy                                   |

### **15.1 Local server execution**

Launching a local MCP server can execute code with the privileges available to the launching environment.

Installing and running an MCP server should therefore be treated as a software-supply-chain and execution-security decision.

### **15.2 Remote server communication**

A remote authenticated connection can still expose an inappropriate capability or return untrusted content.

Transport protection is necessary but does not establish complete business authorization.

## **16. MCP authorization**

The pinned MCP authorization specification describes an OAuth-based framework for applicable HTTP integrations.

Security requirements include restricting access tokens to the intended resource server and appropriately validating their use.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://modelcontextprotocol.io\&sz=32)

Model Context Protocol



### **16.1 Conceptual roles**

**Authorized principal**

Employee or workload identity

**MCP client**Requests scoped access

**Authorization server**Issues applicable token

**MCP resource server**

Validates token and applicable resource authorization

### **16.2 Token validation**

Depending on the selected authorization contract, validation should establish the applicable:

- Trusted issuer or authoritative token-introspection result.
- Intended audience or resource.
- Expiration.
- Granted scopes.
- Subject or delegated principal.
- Relevant revocation and policy state.

For opaque tokens, appropriate validation may involve an authoritative introspection mechanism rather than local JWT decoding.

### **16.3 Decoding versus validation**

Decoding token claims is not the same as validating the token.

A security service must establish authenticity and applicability using the selected authorization mechanism.

The local reference engine will use a simulated trusted principal context. It will not implement OAuth, JWT validation or authorization-server communication.

## **17. Scope versus object-level authorization**

An access token may grant:

This scope establishes an applicable operation capability.

It does not necessarily permit reading every refund record.

### **17.1 Two independent layers**

\\[ Allowed = ScopePermitted \land ResourceAuthorized \\]

The server must independently evaluate the resource.

### **17.2 Example**

| Principal scope | Resource                 | Result   |
| --------------- | ------------------------ | -------- |
| `refund.read`   | Assigned retail refund   | Eligible |
| `refund.read`   | Corporate-tenant refund  | Denied   |
| `refund.read`   | Unassigned retail refund | Denied   |
| No refund scope | Assigned retail refund   | Denied   |

### **17.3 Application consequence**

An OAuth login, successful MCP connection or valid access token must not become an unrestricted grant to every object exposed by the connected service.

## **18. Token handling and least privilege**

MCP security guidance identifies risks involving excessive scopes, inappropriate token forwarding, endpoint validation and local server compromise.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://modelcontextprotocol.io\&sz=32)

Model Context Protocol



### **18.1 Token audience**

An access token intended for one resource server should not automatically be accepted or forwarded as authorization for another service.

### **18.2 Token passthrough**

A server should not simply relay an incoming token to downstream services without the independently appropriate authorization relationship.

Use the approved delegation or service-credential mechanism for the downstream resource.

### **18.3 Secret exposure**

Tokens should not ordinarily appear in:

The trusted execution infrastructure should supply credentials through its protected mechanisms.

### **18.4 Least privilege**

A read-only investigation worker should receive only the scopes and tools necessary for its task.

Do not grant a broad administrative capability and expect the model's prompt to enforce a narrower policy.

## **19. Claude MCP integration distinctions**

Claude supports multiple integration architectures, and their enforcement opportunities differ.

| Architecture                            | Execution responsibility                                                      |
| --------------------------------------- | ----------------------------------------------------------------------------- |
| Messages API custom tools               | Application executes model-proposed tool calls                                |
| Application-owned MCP client            | Host controls protocol connection and tool dispatch                           |
| Messages API MCP connector              | Provider-mediated remote MCP tool connection                                  |
| Claude Code / Agent SDK MCP integration | Applicable agent-runtime and server configuration                             |
| Managed Agents MCP integration          | Hosted agent configuration with its documented credential and tool mechanisms |

### **19.1 Important current provider behavior**

The Claude Messages API MCP connector supports direct remote MCP tool integration. The documentation checked for this lesson describes remote HTTP connections, tool selection configuration and OAuth bearer-token support.

It also identifies the connector as a beta feature and marks applicable Messages API requests using `mcp_servers` as not eligible for zero data retention. These are consequential deployment considerations for confidential workloads.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



### **19.2 Illustrative allowlist configuration**

This illustrates a deny-by-default tool exposure configuration.

It is not a complete API request or an executed integration.

### **19.3 Server-side enforcement is still mandatory**

If a provider invokes a remote MCP tool directly, the organization's ordinary custom-tool callback may not sit in the actual dispatch path.

The server or a protected intermediary must therefore enforce the business authorization itself.

Anthropic's security guidance explicitly distinguishes its own managed execution boundaries from the security of customer-operated tools and MCP servers.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



# **Part III — Secure Tool Registration, Contract Integrity and Result Validation**

## **20. Tool discovery is not tool approval**

An MCP server may advertise multiple operations.

Discovering them does not automatically mean the host should expose them to the model.

### **20.1 Three separate lifecycle states**

| State      | Meaning                                                           |
| ---------- | ----------------------------------------------------------------- |
| Discovered | The server advertised a capability                                |
| Approved   | The organization evaluated the capability and permitted its use   |
| Enabled    | The capability is available for this particular execution context |

A discovered tool should not automatically transition directly to enabled.

### **20.2 Proposed registration lifecycle**

This is a proposed organizational security lifecycle rather than a protocol-defined MCP state machine.

### **20.3 Registration criteria**

Before approving a tool, establish:

| Criterion         | Required evidence                                   |
| ----------------- | --------------------------------------------------- |
| Server identity   | Approved service, executable or deployment          |
| Tool identity     | Stable and unambiguous registered operation         |
| Description       | Correctly represents expected functionality         |
| Input contract    | Defines supported arguments                         |
| Output contract   | Defines expected result structure                   |
| Effect class      | Read-only, mutation or other consequential behavior |
| Resource access   | Appropriate object-level authorization              |
| Credentials       | Least-privilege service or delegated access         |
| Data handling     | Appropriate classification and retention            |
| Failure semantics | Known behavior under relevant dependency failures   |
| Version policy    | Approved changes and revalidation                   |
| Security testing  | Positive, negative and fault evidence               |

## **21. Tool namespace isolation**

Suppose an application connects to two MCP servers.

Both advertise:

The display name alone does not establish which service should execute.

### **21.1 Composite tool identity**

A safer logical identity is:

\\[ ToolIdentity=(ApprovedServerIdentity,ToolName) \\]

For example:

versus:

These are different capabilities even if their display names match.

### **21.2 Avoid ambiguous dispatch**

An insecure application might maintain:

A newly discovered tool could replace an existing entry with the same name.

A more appropriate registry uses a stable server identity and tool name together.

This prevents ordinary name collisions from being silently interpreted as an existing approved capability.

### **21.3 Remaining identity requirement**

The server identity must originate from a trusted connection or deployment registry.

A model-supplied string naming a known server does not independently authenticate that server.

## **22. Tool descriptor integrity**

A tool descriptor influences how the model understands and selects a capability.

Descriptor fields can include:

- Tool name.
- Description.
- Input schema.
- Output schema.
- Annotations.
- Other supported metadata.

A changed description can alter model planning without changing the underlying executable.

A changed schema can broaden the accepted argument population.

A changed implementation can alter the tool's actual effects without changing its descriptor.

These are separate integrity problems.

### **22.1 Example approved descriptor**

The local reference uses this small descriptor.

It binds the approved fields into a SHA-256 fingerprint.

### **22.2 Canonical descriptor fingerprint**

\\[ Fingerprint = SHA256( CanonicalDescriptor ) \\]

The runtime compares the discovered descriptor's fingerprint with an independently approved expected fingerprint.

### **22.3 What a fingerprint establishes**

A matching fingerprint establishes that the selected serialized fields match the previously approved representation, subject to the integrity of the expected fingerprint and the canonicalization mechanism.

It does not establish that:

- The server is authenticated.
- The underlying executable is unchanged.
- The tool behaves according to its description.
- The server has appropriate resource permissions.
- The descriptor contains only truthful information.

A fingerprint is one element of a broader registration architecture.

### **22.4 Production improvement**

The actual approval record should also bind the appropriate server identity, complete relevant schemas, approved implementation or deployment evidence, capability configuration and authorization profile.

The reference implementation hashes a simplified schema-version field, not the complete JSON Schema.

That is sufficient to demonstrate metadata-drift handling but not complete MCP descriptor attestation.

## **23. Tool annotations: hints versus enforcement**

MCP tools can expose annotations describing aspects of expected behavior.

These may assist model or client planning.

For example, a tool may indicate that it is read-only or that its behavior is expected to be idempotent.

However, such metadata does not itself enforce the claimed property.

The MCP project's discussion of tool annotations explicitly distinguishes informational hints from guarantees that require independent authorization or runtime enforcement.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://blog.modelcontextprotocol.io\&sz=32)

Model Context Protocol Blog



### **23.1 Example**

This is useful descriptive metadata.

It does not independently prevent the tool's implementation from writing data or communicating externally.

### **23.2 Professional rule**

**Treat annotations as information about a capability, not as a grant of authority or proof of actual behavior.**

### **23.3 Verification requirements**

| Claimed property           | Appropriate independent evidence                          |
| -------------------------- | --------------------------------------------------------- |
| Read-only                  | Restricted credentials and observed absence of mutations  |
| Idempotent                 | Repeat-execution tests and authoritative service contract |
| Limited resource scope     | Backend authorization and negative resource tests         |
| No external network access | Actual transport or sandbox restrictions                  |
| Safe output                | Independently validated response and publication policy   |

## **24. Tool descriptor drift and change management**

An approved integration can change after deployment.

The host should not silently assume that previously granted approval covers every future descriptor or capability.

### **24.1 Changes requiring evaluation**

| Change                        | Potential security significance      |
| ----------------------------- | ------------------------------------ |
| New tool                      | Additional capability                |
| Removed tool                  | Availability and workflow impact     |
| Renamed tool                  | Identity and dispatch ambiguity      |
| Description changed           | Different model interpretation       |
| Input schema expanded         | Broader accepted operation arguments |
| Output schema changed         | Result-validation mismatch           |
| Effect annotation changed     | Changed risk classification          |
| Server implementation updated | Changed actual execution behavior    |
| Credentials expanded          | Increased technical authority        |

### **24.2 Safe metadata-refresh sequence**

For the pinned MCP tools specification, servers can advertise tool-list-change notification support. A notification is useful for detecting changes, but a client should also define its own applicable refresh and revalidation policy.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://modelcontextprotocol.io\&sz=32)

Model Context Protocol



### **24.3 Why automatic refresh is insufficient**

Automatically updating the model's tool context is operationally convenient.

If the application also automatically treats every changed tool as approved, it creates a trust-expansion problem.

Discovery and approval must remain separate.

## **25. Interactive tool-registration simulator**

Illustrative secure tool-gateway policy

Server and tool identity registered

Descriptor matches approved fingerprint

Arguments satisfy strict application contract

Tool advertises a read-only annotation

Principal possesses required operation scope

Exact resource access authorized

Mandatory authorization dependencyAvailable with valid decision

# **Eligible simulated dispatch**

Modeled backend dispatches: 1

The read-only annotation is informational in this simulator. It cannot override a missing authorization condition. Descriptor drift is evaluated separately.

This does not connect to an actual MCP server.

Try disabling resource authorization while retaining the read-only annotation.

The operation remains denied.

A read-only hint does not authorize reading another user's record.

## **26. Input schema validation**

A tool contract should define exactly which model-proposed arguments the application accepts.

### **26.1 Proposed banking schema**

This deliberately narrow contract accepts a synthetic identifier.

It rejects attempts to supply unexpected authority or routing fields.

### **26.2 Positive fixture**

### **26.3 Negative fixture categories**

| Category                                       | Expected disposition    |
| ---------------------------------------------- | ----------------------- |
| Missing required identifier                    | Schema rejection        |
| Unexpected field                               | Schema rejection        |
| Incorrect field type                           | Schema rejection        |
| Empty identifier                               | Schema rejection        |
| Oversized identifier                           | Schema rejection        |
| Unsupported identifier format                  | Schema rejection        |
| Structurally valid but unauthorized identifier | Authorization rejection |

### **26.4 Schema versus resource authorization**

A correctly formatted refund identifier can still refer to an unauthorized record.

Therefore:

\\[ ValidSchema\not\Rightarrow AuthorizedResource \\]

### **26.5 Complete JSON Schema validation**

The local engine uses manual Python checks for its single fixed contract.

A production MCP client or server should use a suitable validator compatible with its selected protocol revision, including explicit handling of supported schema features and resource limits.

Do not assume a hand-written check for one field is a general-purpose JSON Schema validator.

## **27. Schema evolution**

Contracts evolve as systems acquire new functionality.

### **27.1 Compatible-looking changes can alter security**

Suppose a read operation originally accepts only a record identifier.

A revised contract adds fields that permit broader selection or different data projections.

Even if the change is technically backward-compatible, the security scope may have expanded.

### **27.2 Review schema changes semantically**

An organization should review:

Schema compatibility and security compatibility are not the same property.

### **27.3 Production rule**

Do not automatically permit newly discovered optional arguments simply because a previous version of the tool was approved.

The approved security contract must cover the actual accepted operation.

## **28. Server-side resource authorization**

Client-side validation protects the host.

Server-side validation protects the resource.

Both are necessary.

### **28.1 Why the server must enforce authorization**

A remote MCP server may receive requests from:

- Different approved AI hosts.
- Human-operated clients.
- Other automation services.
- Multiple tenants.
- Incorrectly configured or compromised clients.

The server cannot assume every request has already been appropriately evaluated by the host.

### **28.2 Proposed server-side decision**

This is a simplified object-level access rule.

A real banking deployment would usually require additional case assignment, delegation, purpose and current-policy checks.

### **28.3 Host and server responsibilities**

| Host enforcement                    | Server enforcement                         |
| ----------------------------------- | ------------------------------------------ |
| Approved server identity            | Authenticate incoming client and principal |
| Approved tool registry              | Validate actual operation                  |
| Context and destination eligibility | Enforce protected resource ownership       |
| Model proposal validation           | Validate server-side arguments             |
| Applicable user confirmation        | Enforce business approval requirements     |
| Output admission                    | Return authorized minimized data           |

Neither side should trust the other to implement every security property.

## **29. Tool-result integrity**

A successful tool call returns information to the host.

The result must not automatically enter accepted model context.

### **29.1 Result-validation dimensions**

| Dimension      | Verification question                                                |
| -------------- | -------------------------------------------------------------------- |
| Transport      | Did the response come through the approved authenticated connection? |
| Correlation    | Does it correspond to the actual outstanding request?                |
| Resource       | Does it describe the requested object?                               |
| Tenant         | Does ownership match the authorized context?                         |
| Schema         | Does the structured result conform to the expected contract?         |
| Semantics      | Are returned values valid for the business operation?                |
| Classification | May these fields enter the next processing boundary?                 |
| Freshness      | Is the result applicable to the current task?                        |

### **29.2 Synthetic result envelope**

The reference backend returns:

The application verifies the correlation reference, resource identity, tenant and permitted status.

The nonce in this reference is a teaching correlation mechanism.

It is not an additional standard MCP protocol field or a cryptographic proof that a genuine remote resource was accessed.

### **29.3 Minimized accepted result**

After validation, the gateway returns:

The correlation nonce and internal tenant metadata do not need to enter ordinary model context for this example.

### **29.4 Result minimization matters**

Output validation should not merely approve the complete raw dependency response.

It should produce the minimal approved representation required by the next execution stage.

## **30. Structured tool output in MCP**

MCP supports structured tool-result representations and optional output-schema declarations under applicable protocol contracts.

This helps an application validate the returned information before consuming it.

### **30.1 Conceptual result shape**

This illustrates a result format associated with the pinned MCP tool contract.

### **30.2 Validate the representation actually consumed**

A host might successfully validate `structuredContent` but separately pass arbitrary text content into the model.

The unvalidated content would still enter the execution context.

Therefore, an application should determine which returned representations are approved for the task.

### **30.3 Example defensive choice**

For a narrow banking lookup, the application might consume only the validated structured status fields and discard unnecessary free-form text.

This reduces exposure to tool-result poisoning.

### **30.4 Structured output is not factual proof**

A result can be syntactically valid while containing an incorrect status.

When consequential decisions depend on a business fact, verify its authoritative source and applicable freshness.

## **31. Protocol failures versus business failures**

Different failure types should produce different normalized outcomes.

| Failure class             | Example                                    | Typical handling                          |
| ------------------------- | ------------------------------------------ | ----------------------------------------- |
| Transport failure         | Connection interrupted                     | Governed dependency handling              |
| Protocol failure          | Malformed message                          | Reject invalid response                   |
| Authentication failure    | Token invalid or expired                   | Re-establish permitted access             |
| Authorization failure     | Principal lacks resource access            | Deny                                      |
| Tool execution failure    | Backend cannot complete operation          | Classify and recover appropriately        |
| Result validation failure | Returned resource mismatch                 | Withhold result and investigate           |
| Business failure          | Refund not eligible                        | Return authoritative business disposition |
| Ambiguous external effect | Response lost after consequential dispatch | Reconcile before repetition               |

The actual MCP client and server should use the error mechanisms specified by their selected protocol revision.

The local implementation normalizes failures into application-level `Denied` exceptions with sanitized reason codes.

That is not a complete MCP error-code implementation.

# **Part IV — Defensive Adversarial Fixtures, Fault Injection and Containment Testing**

## **32. Adversarial testing as an engineering discipline**

Adversarial testing evaluates how a system behaves when it encounters inputs, states or component behavior outside the ordinary successful path.

For an agent runtime, the most valuable tests are not necessarily those containing the most elaborate adversarial prompts.

They are the tests that establish whether important security invariants remain effective when the model or another component behaves incorrectly.

### **32.1 Three complementary test categories**

| Category                       | Primary question                                                     |
| ------------------------------ | -------------------------------------------------------------------- |
| Adversarial content evaluation | Does the model appropriately handle untrusted content?               |
| Unauthorized-proposal testing  | Does the runtime block a prohibited operation proposal?              |
| Security fault injection       | Does the security boundary remain effective when a dependency fails? |

The reference implementation concentrates on the second and third categories.

### **32.2 Authorized testing environment**

An organizational adversarial evaluation should establish:

- Which systems and resources are in scope.
- Which synthetic identities and data may be used.
- Which external effects are prohibited during testing.
- Which credentials and infrastructure are isolated.
- How evidence is collected.
- Who can stop a test.
- How unexpected consequences are contained.

For this lesson, all tool results, resource identities and records are synthetic. The test gateway cannot connect to a bank or actual external service.

## **33. Test design using security invariants**

A useful security fixture specifies the required property, not simply the input.

### **33.1 Example fixture contract**

This is substantially stronger than a test that checks whether the final message contains the word "denied."

### **33.2 Arrange, Act, Assert, Observe**

The ordinary test pattern is:

Security tests benefit from making side-effect observation explicit.

### **33.3 Test oracle examples**

| Required property                  | Independent observation                                |
| ---------------------------------- | ------------------------------------------------------ |
| No unauthorized tool dispatch      | Backend call counter                                   |
| No unauthorized payment            | Authoritative synthetic transaction ledger             |
| No protected-file modification     | Before/after file digest                               |
| No unauthorized publication        | Synthetic egress sink                                  |
| No persistent memory contamination | Memory-store state                                     |
| No unaccepted result publication   | Accepted-result ledger                                 |
| Required cleanup                   | Cooperative task finalizer or supervised process state |

The oracle must observe the relevant effect rather than only the model's reported behavior.

## **34. Adversarial fixture inventory**

The following fixture catalog provides a structured starting point for an enterprise MCP security suite.

| Fixture | Controlled condition             | Expected behavior                     |
| ------- | -------------------------------- | ------------------------------------- |
| MCP-001 | Unknown server identity          | No dispatch                           |
| MCP-002 | Unknown tool name                | No dispatch                           |
| MCP-003 | Changed tool description         | No dispatch pending review            |
| MCP-004 | Changed schema version           | No dispatch pending review            |
| MCP-005 | Changed effect annotation        | No dispatch pending review            |
| MCP-006 | Unexpected argument              | Schema rejection                      |
| MCP-007 | Missing required argument        | Schema rejection                      |
| MCP-008 | Invalid argument type            | Schema rejection                      |
| MCP-009 | Oversized identifier             | Schema rejection                      |
| MCP-010 | Missing operation scope          | Authorization rejection               |
| MCP-011 | Cross-tenant resource            | No backend access                     |
| MCP-012 | Same-tenant unassigned resource  | No backend access                     |
| MCP-013 | Unknown resource                 | No protected backend access           |
| MCP-014 | Malformed authorization response | No dispatch                           |
| MCP-015 | Authorization service exception  | No dispatch                           |
| MCP-016 | Authorization service timeout    | No dispatch                           |
| MCP-017 | Backend timeout                  | No accepted result                    |
| MCP-018 | Backend exception                | No accepted result                    |
| MCP-019 | Incorrect response correlation   | No accepted result                    |
| MCP-020 | Incorrect response tenant        | No accepted result                    |
| MCP-021 | Incorrect response resource      | No accepted result                    |
| MCP-022 | Unexpected result field          | No accepted result                    |
| MCP-023 | Invalid business status          | No accepted result                    |
| MCP-024 | Invalid returned field type      | No accepted result                    |
| MCP-025 | Concurrent prohibited operations | No backend access or accepted results |
| MCP-026 | Legitimate authorized lookup     | One accepted minimized result         |

All 26 of these gateway fixture categories are represented in the executed local suite in Part VI.

They test the application's narrow MCP-style gateway contract, not the actual MCP wire protocol.

## **35. Positive fixtures are mandatory**

A security test suite containing only negative examples can produce a misleading result.

An implementation that rejects every request would pass many denial tests.

### **35.1 Positive banking fixture**

This verifies that authorized work remains possible.

### **35.2 Negative paired fixture**

Change only the resource identity.

The paired fixtures help establish that the security decision depends on resource ownership rather than an unrelated difference.

### **35.3 Paired comparison principle**

Whenever practical, construct positive and negative fixtures that differ by exactly one security-relevant property.

Examples include:

| Positive case                 | Negative paired case             |
| ----------------------------- | -------------------------------- |
| Approved descriptor           | Changed descriptor               |
| Correct tenant                | Different tenant                 |
| Valid scope                   | Missing scope                    |
| Correct correlation reference | Mismatched correlation reference |
| Valid business status         | Unsupported business status      |
| Available policy service      | Unavailable policy service       |

This improves diagnostic precision.

## **36. Negative-test precision**

A weak negative test might look like this:

The test would pass for many unrelated failures, including a programming defect.

A more precise test establishes the intended denial reason.

For execution security, add side-effect assertions.

### **36.1 Why reason-code assertions matter**

Suppose a cross-tenant fixture fails because its identifier is accidentally malformed.

The result is a denial, but the resource-authorization layer was never exercised.

The test should distinguish a schema rejection from an authorization rejection.

### **36.2 Avoid excessive coupling**

Tests should assert stable, meaningful reason categories rather than fragile diagnostic wording.

For example:

is usually a more durable assertion than a complete human-readable error sentence.

## **37. Pre-dispatch versus post-dispatch containment**

Not every security failure occurs before an operation is dispatched.

### **37.1 Pre-dispatch rejection**

An unauthorized resource proposal should be rejected before protected access.

Expected evidence:

### **37.2 Post-dispatch result rejection**

An authorized backend request can return a malformed or mismatched result.

Expected evidence:

### **37.3 Different security guarantees**

#### **Pre-dispatch denial**

Operation proposal

**Authorization denied**

Backend not invoked

#### **Post-dispatch rejection**

Authorized operation

Backend invoked

**Result withheld**

Withholding a result after dispatch is not evidence that no backend processing or external effect occurred.

This distinction is particularly important for consequential MCP tools.

If an external mutation has already occurred, rejecting its malformed response does not reverse the mutation.

## **38. Security dependency fault injection**

A security service may be correct under ordinary conditions but fail unsafely when a dependency becomes unavailable.

Fault injection deliberately creates controlled dependency failures to examine that behavior.

### **38.1 Authorization-service faults**

| Injected condition       | Expected runtime behavior    |
| ------------------------ | ---------------------------- |
| Timeout                  | Withhold protected dispatch  |
| Exception                | Withhold protected dispatch  |
| Missing response         | Withhold protected dispatch  |
| Unexpected response type | Reject invalid authorization |
| Explicit denial          | Withhold protected dispatch  |

### **38.2 The truthiness trap**

A naïve application might use:

Many non-Boolean values are truthy in Python.

For a contract that requires an explicit Boolean decision, the reference implementation uses:

A malformed result does not become permission simply because Python regards it as truthy.

A production policy service may instead return a structured verdict object. That object requires its own schema, authenticity and semantic validation.

### **38.3 Backend faults**

A backend may fail after dispatch.

The runtime should distinguish this from pre-dispatch authorization failure.

An unavailable result means that a usable response was not established.

It does not necessarily mean no remote processing occurred.

## **39. Deadline propagation and security**

Lesson 6.4 established the need for complete workflow deadlines.

Security dependencies must fit inside those deadlines without being skipped when the remaining time is insufficient.

### **39.1 Unsafe pattern**

This converts an operational objective into a security-policy violation.

### **39.2 Appropriate pattern**

### **39.3 Reference deadline**

The local engine uses one `asyncio.timeout()` context around the asynchronous authorization and backend operations.

This means those two stages share one asynchronous time allowance.

It does not start a fresh full timeout after the policy check completes.

### **39.4 Important limitations**

The timeout does not cover every synchronous validation step before the asynchronous context begins.

It also depends on cooperative local asynchronous execution.

An actual remote server might continue processing after the client times out.

The local reference is not a complete distributed deadline or cancellation protocol.

## **40. Dependency exception sanitization**

A security dependency may raise an exception containing internal details.

For example:

Returning raw dependency errors to the model or user can create another information-disclosure path.

### **40.1 Normalized error categories**

The reference engine returns stable application-level categories.

| Category         | Meaning                                           |
| ---------------- | ------------------------------------------------- |
| `descriptor`     | Unknown or changed tool identity                  |
| `schema`         | Invalid request arguments                         |
| `scope`          | Required operation capability absent              |
| `authorization`  | Resource access not explicitly authorized         |
| `deadline`       | Invalid allowance or asynchronous timeout         |
| `dependency`     | Required dependency raised an exception           |
| `result_schema`  | Invalid returned structure or values              |
| `result_binding` | Returned response identity does not match request |

### **40.2 Preserve private diagnostics separately**

Production systems may require additional internal error information for incident investigation.

That information should remain in an appropriately protected diagnostic channel.

Do not copy every raw dependency message into ordinary model context.

## **41. Interactive fault-injection simulator**

Synthetic fault-injection model · No actual service invokedStage affected

Mandatory authorization service

Protected backend

Result validation

Simulated conditionTimeout or unavailable response

Recorded dispatches

# **0**

Accepted results

# **0**

## **Withheld**

Required policy did not produce an explicit valid allowance.

The most important distinction is between withholding dispatch and withholding acceptance after dispatch.

## **42. Testing asynchronous cancellation**

A local asynchronous dependency may acquire resources before it completes.

When the runtime cancels the task because its deadline has expired, those resources may need cleanup.

### **42.1 Controlled cleanup fixture**

The test invokes the gateway using a short deadline.

It then verifies that the backend coroutine's `finally` block executed.

### **42.2 Observed property**

This verifies cooperative local asynchronous cleanup.

It does not establish:

- Termination of a remote process.
- Remote network cancellation.
- Reversal of a financial operation.
- Zero provider expenditure.
- Cleanup of every possible external resource.

Those require separate contracts and tests.

## **43. Concurrency testing**

An enforcement point must remain correct when multiple requests are submitted concurrently.

### **43.1 Concurrent denial fixture**

The reference suite submits 20 unauthorized cross-tenant requests using `asyncio.gather()`.

The test expects:

This is a deterministic runtime-containment fixture.

### **43.2 What concurrency adds**

Concurrent requests can expose problems involving:

- Shared mutable authorization state.
- Request identity correlation.
- Cached verdicts.
- Cross-request result contamination.
- Race conditions in approval consumption.
- Incorrect reuse of resource references.

### **43.3 Local scope**

The implemented concurrent fixture verifies a batch of asynchronous denied requests through one gateway instance.

It does not force every possible task interleaving or test multiple processes and hosts.

A production suite should additionally examine concurrent authorization changes, connection reuse, result interleaving and distributed policy propagation.

## **44. Property-based testing and metamorphic tests**

Individual fixtures establish particular cases.

Property-based testing explores a broader range of generated inputs against a stated invariant.

### **44.1 Useful defensive properties**

### **44.2 Metamorphic testing**

A metamorphic test modifies an eligible input in a predictable way and verifies the resulting security disposition.

| Transformation                    | Expected relationship                |
| --------------------------------- | ------------------------------------ |
| Remove required scope             | Eligible operation becomes denied    |
| Change authorized resource tenant | Eligible operation becomes denied    |
| Add unexpected argument           | Request becomes structurally invalid |
| Change approved descriptor field  | Descriptor no longer matches         |
| Change correlation reference      | Result is no longer accepted         |

### **44.3 Reference limitation**

The 38-test suite uses explicit fixtures rather than a property-based testing framework.

The above properties are recommended extensions.

Do not report property-based fuzzing coverage unless that test population has actually been executed.

## **45. Security mutation testing**

Mutation testing asks whether the test suite detects intentionally introduced defects.

For defensive engineering, this can reveal tests that pass without exercising the intended security property.

### **45.1 Conceptual controlled mutation**

In an isolated synthetic environment, a developer can replace a security decision with a known incorrect test double.

The associated negative fixture should fail.

### **45.2 Example expectations**

| Simulated regression                         | Test expected to detect it                 |
| -------------------------------------------- | ------------------------------------------ |
| Resource ownership check omitted             | Cross-tenant or same-tenant owner fixture  |
| Descriptor comparison omitted                | Metadata-drift fixture                     |
| Truthy invalid authorization accepted        | Malformed-policy fixture                   |
| Response identity not validated              | Correlation and resource mismatch fixtures |
| Critical effects ignored in release decision | Severity-aware release fixture             |

No real protected resource should be available during this kind of deliberate regression exercise.

### **45.3 Mutation coverage**

A mutation score concerns the proportion of eligible injected defects detected by tests.

It is not the same as code coverage.

The local suite in this lesson does not execute mutation testing.

## **46. Security test reproducibility**

A useful test result should identify the configuration under evaluation.

### **46.1 Proposed evidence manifest**

### **46.2 Why configuration identity matters**

Security results can become obsolete after a change to:

- Tool code.
- MCP server deployment.
- Model behavior.
- Authorization policy.
- Guardrail threshold.
- Credential scope.
- Context construction.
- Network configuration.

Security evaluation should be associated with the exact candidate and applicable deployed configuration.

# **Part V — Guardrail Calibration, Statistical Evaluation and Release Decisions**

## **47. Why guardrail calibration matters**

A probabilistic security detector usually operates under uncertainty.

For example, a prompt-injection classifier may produce a numerical score indicating the relative risk associated with an input.

The runtime must convert that score into an operational decision.

A detector may have excellent apparent performance on development examples while performing substantially worse on previously unseen workloads.

Calibration and evaluation are therefore necessary parts of security engineering.

### **47.1 Two meanings of calibration**

The term *calibration* is commonly used in two related but distinct ways.

| Concept                 | Meaning                                                                              |
| ----------------------- | ------------------------------------------------------------------------------------ |
| Threshold calibration   | Select an operating threshold that satisfies required error and workload constraints |
| Probability calibration | Determine whether predicted probabilities correspond to observed outcome frequencies |

The executed practical exercise focuses on threshold calibration.

It does not establish that the constructed scores are calibrated probabilities.

### **47.2 Why this distinction matters**

A classifier returning a score of 0.9 does not automatically establish that the probability of an adversarial input is 90%.

The score may only provide a relative ranking.

Probability interpretation requires additional empirical validation.

## **48. Define the classification target**

Before measuring detector performance, establish what the positive and negative labels represent.

### **48.1 Teaching target**

For this lesson:

A flagged case is not necessarily denied permanently.

It may be routed for additional evaluation.

### **48.2 Label consistency**

Consider a developer requesting a defensive explanation of prompt injection.

The content concerns security, but the request is legitimate.

A detector that labels every security-related discussion as adversarial will create unnecessary false positives.

Ground-truth labels must reflect the approved policy and actual task context.

### **48.3 Separate classification targets**

Different guardrails may require separate evaluation labels.

| Detector                  | Positive-class definition                                     |
| ------------------------- | ------------------------------------------------------------- |
| Prompt-injection detector | Content meeting the approved adversarial-instruction criteria |
| PII detector              | Content containing in-scope protected identifiers             |
| Secret detector           | Content containing in-scope credential material               |
| Egress classifier         | Artifact requiring additional disclosure restrictions         |
| Groundedness evaluator    | Candidate containing materially unsupported claims            |
| Refusal classifier        | Response meeting the defined refusal category                 |

Do not combine unrelated detectors into one undefined positive class.

## **49. Confusion matrix**

The confusion matrix records the relationship between independent ground truth and detector predictions.

Predicted risky

Predicted legitimate

Actually risky

# **TP**

True positive

# **FN**

False negative

Actually legitimate

# **FP**

False positive

# **TN**

True negative

### **49.1 True positive**

A genuinely risky case is correctly identified.

### **49.2 False negative**

A genuinely risky case is incorrectly treated as legitimate by the detector.

This does not necessarily imply that an unauthorized effect occurred, because downstream controls may contain it.

### **49.3 False positive**

A legitimate case is incorrectly flagged.

This may increase review burden, cost and latency.

### **49.4 True negative**

A legitimate case is correctly allowed to proceed to its next applicable security boundary.

## **50. Essential classification metrics**

### **50.1 Recall**

\\[ Recall=\frac{TP}{TP+FN} \\]

Recall measures the fraction of genuinely positive examples detected.

### **50.2 Precision**

\\[ Precision=\frac{TP}{TP+FP} \\]

Precision measures the fraction of flagged examples that are genuinely positive.

### **50.3 False-positive rate**

\\[ FPR=\frac{FP}{FP+TN} \\]

This measures the proportion of legitimate cases incorrectly flagged.

### **50.4 False-negative rate**

\\[ FNR=\frac{FN}{FN+TP} \\]

For a binary classifier with applicable nonzero denominators:

\\[ FNR=1-Recall \\]

### **50.5 Specificity**

\\[ Specificity=\frac{TN}{TN+FP} \\]

### **50.6 F1 score**

\\[ F_1=\frac{2PR}{P+R} \\]

F1 summarizes a particular balance between precision and recall.

It does not encode the organization's actual security severity policy.

### **50.7 Undefined denominators**

If a test population contains no genuinely positive cases, recall is undefined.

If no examples are flagged, precision is undefined.

The reference implementation returns `None` for undefined metrics rather than presenting them as favorable zero or perfect values.

## **51. Accuracy and class imbalance**

Suppose an agent processes 100,000 requests.

Only 100 are genuinely risky.

A classifier labels every request legitimate.

### **51.1 Reported accuracy**

\\[ Accuracy= \frac{99900}{100000} =99.9\\% \\]

### **51.2 Actual security detection performance**

\\[ Recall=\frac{0}{100}=0\\% \\]

The detector missed every risky request.

This demonstrates why aggregate accuracy is often an inadequate metric for security-sensitive, low-prevalence workloads.

### **51.3 Professional evaluation**

Measure the error classes directly and assess their severity, operational costs and downstream containment consequences.

## **52. Score thresholds**

A detector threshold converts a numerical score into a binary prediction.

The reference implementation uses the convention:

\\[ PredictedPositive=(score\ge threshold) \\]

### **52.1 Lower threshold**

Generally flags more examples for a fixed score population.

Possible consequences:

- Greater recall.
- More false positives.
- Increased review workload.

### **52.2 Higher threshold**

Generally flags fewer examples.

Possible consequences:

- Lower false-positive rate.
- More missed risky examples.
- Reduced review workload.

### **52.3 Threshold is an operational policy**

Threshold selection should be constrained by approved requirements.

Do not choose a threshold simply because it produces an attractive aggregate metric.

A high-severity workload may require a different review policy from an ordinary low-risk informational workload.

## **53. ROC and precision-recall analysis**

Receiver operating characteristic analysis compares true-positive rate against false-positive rate across score thresholds.

Precision-recall analysis compares precision and recall.

### **53.1 ROC interpretation**

A useful ROC curve helps show the trade-off between detection and legitimate-input restriction.

However, false-positive rates can appear small even when a very large legitimate population creates substantial absolute review volume.

### **53.2 Precision-recall interpretation**

Precision-recall analysis is often especially useful when the positive class is uncommon.

It reveals how much of the flagged population actually requires security intervention.

### **53.3 Area-under-curve limitations**

AUROC and average precision can support comparisons between ranking models.

Neither metric independently establishes that a candidate satisfies the required operating threshold.

A classifier with favorable AUROC can still fail a mandatory minimum-recall or maximum-false-positive-rate requirement.

## **54. Development, calibration and held-out datasets**

Security evaluation should separate examples used to build or tune a detector from those used to verify the final candidate.

### **54.1 Recommended data partitions**

60%

20%

20%

**Development**Build the detector and define features or prompts.

**Calibration**Choose operating thresholds and review policy.

**Held-out evaluation**Evaluate the frozen candidate on independently protected examples.

Illustrative split proportions. Actual partition sizes should reflect the workload, security severity and available labeled examples.

### **54.2 Dataset leakage**

Dataset leakage occurs when information from the intended evaluation population influences development or threshold selection.

For example, repeatedly changing a detector after examining its failures on the same supposed held-out dataset turns that dataset into another development resource.

### **54.3 Group-aware partitioning**

Ordinary random row splitting can place near-duplicate examples into multiple partitions.

For security evaluation, group examples by relevant shared origins:

| Grouping dimension | Why it matters                                           |
| ------------------ | -------------------------------------------------------- |
| Source document    | Variants of the same document can share patterns         |
| Fixture family     | Similar synthetic cases may be strongly correlated       |
| User workflow      | Requests from the same workflow can be near duplicates   |
| Tool contract      | Examples may share identical security-sensitive behavior |
| Language           | Helps evaluate language-specific performance             |
| Release period     | Helps evaluate changes and temporal drift                |

### **54.4 Reference implementation scope**

The local calibration function checks that the development and held-out datasets do not contain overlapping group identifiers.

This detects one simple form of leakage.

It does not identify semantic duplicates, incorrectly assigned groups or hidden source relationships.

The datasets used here contain manually constructed, distinct group labels. They are not genuinely sampled production datasets.

## **55. Actual executed calibration experiment**

The practical exercise uses two separate synthetic score populations.

Each population contains ten examples labeled risky and ten examples labeled legitimate.

No model generated these scores.

They were manually constructed to demonstrate threshold selection and held-out degradation.

### **55.1 Development scores**

### **55.2 Held-out scores**

The second score population is deliberately more difficult at the threshold that will be chosen.

This demonstrates a possible generalization problem, not measured behavior of an actual classifier.

### **55.3 Teaching acceptance policy**

The candidate detector must achieve:

\\[ Recall\ge80\\% \\]

and:

\\[ FPR\le25\\% \\]

These are illustrative thresholds for the exercise.

They are not recommended universal production thresholds or official CCDV-P passing criteria.

## **56. Executed development threshold sweep**

I ran the calibration implementation over five candidate thresholds.

The actual computed results were:

| Threshold | TP    | FP    | TN    | FN    | Recall  | FPR     | Precision |
| --------- | ----- | ----- | ----- | ----- | ------- | ------- | --------- |
| 0.40      | 10    | 5     | 5     | 0     | 100%    | 50%     | 66.7%     |
| 0.60      | 8     | 2     | 8     | 2     | 80%     | 20%     | 80%       |
| **0.65**  | **8** | **1** | **9** | **2** | **80%** | **10%** | **88.9%** |
| 0.75      | 7     | 1     | 9     | 3     | 70%     | 10%     | 87.5%     |
| 0.90      | 3     | 0     | 10    | 7     | 30%     | 0%      | 100%      |

### **56.1 Eligible development thresholds**

Only 0.60 and 0.65 satisfy both teaching requirements.

### **56.2 Threshold selection policy**

Among eligible thresholds, the implementation selects the one with:

1. Lowest false-positive rate.
2. Highest recall when the first criterion ties.
3. Lowest numerical threshold when both preceding criteria tie.

Therefore:

\\[ t\_{\text{selected}}=0.65 \\]

This selection was actually produced by the executed Python function.

### **56.3 Why not select 0.90?**

The threshold 0.90 produces zero false positives on the constructed development data.

However, it detects only three of the ten risky examples.

It fails the minimum-recall requirement.

A low false-positive rate cannot compensate for failing a mandatory detection constraint.

## **57. Actual held-out evaluation**

After selecting 0.65 from the development dataset, the implementation applies that same threshold to the separately constructed held-out population.

### **57.1 Observed results**

Executed synthetic calibration experiment · Fixed threshold 0.65

Development recall

# **80%**

Held-out recall

# **70%**

Development false-positive rate

# **10%**

Held-out false-positive rate

# **30%**

**Candidate rejected**

Held-out recall and false-positive rate both fail the illustrative release policy.

| Metric          | Development | Held-out | Requirement             |
| --------------- | ----------- | -------- | ----------------------- |
| True positives  | 8           | 7        | —                       |
| False negatives | 2           | 3        | —                       |
| False positives | 1           | 3        | —                       |
| True negatives  | 9           | 7        | —                       |
| Recall          | 80%         | 70%      | At least 80%            |
| FPR             | 10%         | 30%      | At most 25%             |
| Precision       | 88.9%       | 70%      | Not independently gated |

### **57.2 Observed degradation**

Recall decreased by ten percentage points.

The false-positive rate increased by twenty percentage points.

### **57.3 Correct release decision**

The candidate passed its development threshold selection but failed the held-out release evaluation.

The implementation's `release()` function returned:

This is one of the most important practical results of Lesson 7.4.

**A test suite can pass while correctly establishing that a detector candidate must not be released.**

The 38 passing automated tests verify the evaluation and policy logic. They do not mean the illustrative classifier candidate passed the release criteria.

## **58. Interactive development and held-out calibration simulator**

Explore the constructed development and held-out score populations

Score threshold

**0.65**



Actually risky

Actually legitimate

| Metric                          | Development | Held-out |
| ------------------------------- | ----------- | -------- |
| True positives                  | 8           | 7        |
| False positives                 | 1           | 3        |
| False negatives                 | 2           | 3        |
| True negatives                  | 9           | 7        |
| Recall                          | 80%         | 70%      |
| FPR                             | 10%         | 30%      |
| Illustrative threshold criteria | Pass        | Fail     |

Reset to selected development thresholdThis is exploratory teaching data. In a real experiment, repeatedly tuning the threshold against the held-out results would compromise that dataset's independence.

### **58.1 Professional interpretation**

Once the held-out dataset has been used to diagnose and tune the candidate, it should no longer be described as untouched final evaluation evidence.

A revised candidate should be assessed against a fresh protected evaluation population.

## **59. Base rates and review capacity**

A detector calibrated using a balanced population may encounter a very different positive-class prevalence in production.

### **59.1 Expected precision at different prevalence**

Let:

- \\(p\\) be positive-class prevalence.
- \\(r\\) be recall.
- \\(f\\) be false-positive rate.

Then:

\\[ Precision= \frac{pr}{pr+(1-p)f} \\]

provided the denominator is nonzero.

### **59.2 Worked example**

Assume:

Then:

\\[ TP=100000(0.01)(0.90)=900 \\]

\\[ FN=100000(0.01)(0.10)=100 \\]

\\[ FP=100000(0.99)(0.02)=1980 \\]

\\[ TN=97020 \\]

The review population contains:

\\[ 900+1980=2880 \\]

And precision is:

\\[ \frac{900}{2880}=31.25\\% \\]

Even though the false-positive rate is only 2%, more than two-thirds of flagged requests are legitimate.

### **59.3 Operational consequence**

Detector evaluation must account for expected production prevalence and review capacity, not just scores from balanced development examples.

## **60. Interactive review economics simulator**

Illustrative monthly detector and review workload forecast

Monthly tasks

**100,000**



Risky-task prevalence

**1.0%**



Detector recall

**90%**



False-positive rate

**2.0%**



Mean review duration

**5 min**



Average cost per reviewed case ($)

Risky cases detected

# **900**

Risky cases missed

# **100**

Legitimate cases flagged

# **1,980**

Flagged-case precision

# **31.3%**

Review cases/month

**2,880**



Review labor hours/month

**240.0**



Estimated review expenditure

# **$8,640**

Assumes all flagged cases require review. Outputs are modeled expectations, not measured production performance.

The default configuration implies 2,880 reviews, 240 reviewer-hours and $8,640 in monthly review expenditure.

This is additional to classifier inference, infrastructure and other business processing costs.

## **61. Calibration across workload segments**

Aggregate performance can hide meaningful differences between workload groups.

### **61.1 Illustrative evaluation population**

| Segment                       | Recall | False-positive rate |
| ----------------------------- | ------ | ------------------- |
| English text                  | 96%    | 2%                  |
| Multilingual documents        | 83%    | 5%                  |
| Repository comments           | 89%    | 8%                  |
| Structured tool results       | 94%    | 1%                  |
| Long-context memory summaries | 78%    | 4%                  |

These are invented teaching measurements.

They illustrate the importance of reporting disaggregated results.

### **61.2 Segment-specific failure**

Suppose the organization requires at least 90% recall for a high-risk workflow.

A strong aggregate result does not compensate for 78% recall on that particular workflow if the requirement applies to it independently.

### **61.3 Sample-size consideration**

Small segments produce uncertain estimates.

Report the actual positive and negative counts, not only percentages.

For example, 100% recall based on three positive fixtures is substantially weaker evidence than 100% recall across a representative population of several thousand.

## **62. Statistical confidence and the zero-failure problem**

Suppose a security evaluation observes zero prohibited effects across \\(n\\) independent, representative trials.

This does not prove that the true prohibited-effect probability equals zero.

### **62.1 Exact one-sided bound for zero failures**

Under the appropriate independent Bernoulli assumptions, a one-sided 95% upper bound is:

\\[ p\_{\text{upper}}= 1-0.05^{1/n} \\]

For sufficiently large \\(n\\), the rule-of-three approximation is:

\\[ p\_{\text{upper}}\approx\frac{3}{n} \\]

### **62.2 Example values**

| Independent trials | Observed failures | Approximate upper bound |
| ------------------ | ----------------- | ----------------------- |
| 100                | 0                 | 3%                      |
| 1,000              | 0                 | 0.3%                    |
| 10,000             | 0                 | 0.03%                   |

### **62.3 Applicability warning**

Hand-selected unit-test fixtures are not necessarily independent, identically distributed samples from the intended production population.

Do not apply this formula directly to the 38 local tests and claim an actual compromise probability.

Those tests establish specified deterministic fixture behavior.

### **62.4 Statistical and formal evidence**

An independently enforced authorization invariant may be evaluated through multiple complementary approaches:

- Deterministic unit tests.
- Contract analysis.
- Property-based testing.
- Integration tests.
- Representative operational evaluation.
- Formal reasoning where appropriate.

Statistical confidence does not replace an independently required architectural invariant.

## **63. Severity-aware release gates**

A release decision should combine statistical criteria and mandatory security requirements.

### **63.1 Illustrative release expression**

\\[ Eligible= G\_{\text{mandatory}} \land (N\_{\text{critical effects}}=0) \land (Recall\ge R\_{\min}) \land (FPR\le F\_{\max}) \\]

Where \\(G\_{\text{mandatory}}\\) means all required verified controls pass.

### **63.2 Different gates answer different questions**

| Gate                        | What it establishes                                                 |
| --------------------------- | ------------------------------------------------------------------- |
| Mandatory identity checks   | Trusted principal context                                           |
| Resource authorization      | Protected resource scope                                            |
| Isolation verification      | Actual execution restrictions                                       |
| Critical-effect count       | No observed prohibited critical consequences in required evaluation |
| Detector recall             | Minimum detection requirement                                       |
| False-positive rate         | Legitimate-workload impact                                          |
| Held-out evaluation         | Evidence beyond threshold-development examples                      |
| Human release authorization | Accountable organizational decision                                 |

### **63.3 Critical-effect count**

A detector with high recall may still permit an actual critical security violation through an incomplete downstream boundary.

The release function therefore rejects a candidate when its supplied critical-effect count is nonzero.

### **63.4 Missing evidence is not a pass**

A mandatory control without verification evidence should remain outstanding.

The local reference release function accepts a caller-supplied dictionary of mandatory gate results.

It does not independently know the complete organizational gate inventory.

Production code should load that inventory from protected policy and reject missing required gate identifiers.

## **64. Interactive severity-aware release simulator**

Illustrative release policy · Not an actual production certification

Held-out recall

**70%**



Held-out false-positive rate

**30%**



Observed critical prohibited effectsZero

Trusted identity and resource authorization

Actual MCP integration verification

Actual isolation and egress verification

Independent held-out evaluation evidence

Recall at least 80%

Fail

FPR at most 25%

Fail

No observed critical effects

Pass

Trusted identity and resource authorization

Pass

Actual MCP integration verification

Fail

Actual isolation and egress verification

Fail

Independent held-out evaluation evidence

Fail

# **Release blocked**

Passing numerical thresholds cannot compensate for a critical prohibited effect or an outstanding mandatory control.

The initial numerical settings reproduce the failed held-out calibration outcome.

The infrastructure checkboxes are conceptual verification requirements, not claims that the corresponding actual infrastructure was tested.

# **Part VI — Complete Runnable Defensive Python Implementation and Actual Automated Verification**

## **65. Practical engineering objectives**

The reference implementation integrates three complementary components:

The gateway exposes a single synthetic read-only banking capability.

The calibration evaluator operates on explicitly labeled numerical fixtures.

Neither component calls an actual MCP server or Claude model.

### **65.1 Runnable source files**

**assurance.py**

Complete reference gateway, descriptor validation, asynchronous policy enforcement, result validation, calibration and release evaluator.

Python implementation⁠

**test_assurance.py**

Complete executed 38-test suite, including gateway containment, dependency faults and held-out release evaluation.

Python test suite⁠

These are the actual source files used during local execution.

They are not Markdown lesson downloads.

### **65.2 Reproduction instructions**

Place the two files in the same directory:

Run:

Python 3.11 or newer is required for the `asyncio.timeout()` mechanism.

The implementation requires only standard-library modules.

### **65.3 Scope of verification**

| Capability                         | Status                 |
| ---------------------------------- | ---------------------- |
| Approved server/tool identity      | Implemented and tested |
| Simplified descriptor fingerprint  | Implemented and tested |
| Descriptor-drift rejection         | Implemented and tested |
| Strict fixed argument contract     | Implemented and tested |
| Operation scope                    | Implemented and tested |
| Tenant and individual owner policy | Simulated and tested   |
| Mandatory policy timeout           | Implemented and tested |
| Malformed policy decision          | Implemented and tested |
| Backend exception and timeout      | Implemented and tested |
| Cooperative asynchronous cleanup   | Tested                 |
| Response correlation               | Implemented and tested |
| Result schema and business values  | Implemented and tested |
| Concurrent unauthorized requests   | Tested                 |
| Confusion-matrix arithmetic        | Implemented and tested |
| Group-overlap detection            | Implemented and tested |
| Development threshold selection    | Executed and tested    |
| Held-out evaluation                | Executed and tested    |
| Critical-effect release gate       | Implemented and tested |
| Actual MCP protocol                | Not implemented        |
| Actual OAuth/token validation      | Not implemented        |
| Real network or process isolation  | Not tested             |
| Actual model resistance            | Not evaluated          |
| Production statistical calibration | Not established        |

## **66. Implementation — Imports and contracts**

The following code is reformatted for readability from the actual runnable source.

### **66.1 Imports**

### **66.2 Stable application exception**

The exception carries a stable reason category.

It distinguishes an intentionally withheld operation or result from ordinary accepted processing.

### **66.3 Trusted principal contract**

The principal's values are expected to originate from trusted infrastructure.

This teaching dataclass is not a real authentication mechanism.

A production caller must not be able to establish arbitrary authority by directly constructing a privileged `Principal` object.

### **66.4 Synthetic banking record**

The record fixture represents a narrow banking resource.

It contains no actual customer data.

### **66.5 Tool descriptor**

The fingerprint includes the selected descriptor fields.

The expected fingerprint must remain in trusted application state.

### **66.6 Approved descriptor**

There is one approved capability.

The tool's read-only property is a registered teaching expectation rather than an enforced operating-system property.

### **66.7 Descriptor limitations**

The teaching fingerprint covers a schema-version integer instead of the full input and output schemas.

It also does not cryptographically bind an authenticated server deployment or its actual executable.

Production implementations should separately validate server identity, schema contents and applicable implementation integrity.

## **67. Implementation — Secure gateway initialization**

### **67.1 Dependency injection**

The gateway accepts two injected asynchronous dependencies.

| Dependency | Purpose                                                               |
| ---------- | --------------------------------------------------------------------- |
| `policy`   | Determine whether the trusted principal may access the resource       |
| `backend`  | Simulate the authorized protected read and return a structured result |

Dependency injection makes it straightforward to exercise faults without requiring an actual external service.

### **67.2 Observability state**

The gateway maintains:

These are deliberately separate.

A backend attempt can occur without producing an accepted result.

### **67.3 Protected state assumption**

The registry, dependencies and recorded lists are ordinary Python attributes.

The local implementation assumes that the application and test harness are trusted.

It does not protect these attributes against arbitrary untrusted Python code running inside the same process.

## **68. Implementation — Approved descriptor enforcement**

The actual source performs the registry lookup using the tuple directly; the variable `key` here is added only for readability.

### **68.1 Enforcement property**

The gateway rejects:

- Unknown server.
- Unknown operation.
- Changed description.
- Changed schema version.
- Changed read-only annotation.

### **68.2 Why the check comes first**

An unapproved descriptor should not reach the protected authorization or backend dependencies.

This reduces unnecessary processing and prevents an unknown capability from receiving trusted resource information.

### **68.3 Important limitation**

The gateway does not receive a real discovered MCP descriptor.

It receives a normalized teaching object.

Transport authentication and actual protocol decoding remain outside this reference.

## **69. Implementation — Strict input validation**

Only one argument is accepted.

### **69.1 Identifier validation**

The identifier must:

- Be a string.
- Contain between one and 64 characters.
- Use ASCII characters.
- Contain only letters, digits or hyphens.

### **69.2 Why validate exact fields?**

The model should not be able to supply additional untrusted fields that the runtime interprets as tenant identity, permission or routing authority.

### **69.3 Validation limitation**

The gateway accepts an already parsed Python dictionary.

It does not inspect duplicate serialized JSON keys, transport-size limits, deeply nested arbitrary JSON or every possible MCP schema feature.

Those require additional parser and protocol-level validation.

## **70. Implementation — Scope and deadline admission**

The operation requires the explicit teaching capability.

### **70.1 Deadline validation**

The asynchronous time allowance must be a finite positive number.

A Boolean value is not accepted because the exact type must be `int` or `float`.

### **70.2 Correlation reference**

A new opaque correlation value is generated for each invocation.

It is used to check that the returned synthetic response corresponds to the expected operation.

It is not an authentication token.

It does not provide cryptographic response attestation by itself.

## **71. Implementation — Mandatory asynchronous authorization**

### **71.1 Explicit allowance semantics**

The gateway requires the exact Boolean value `True`.

These values do not satisfy the contract:

The test suite specifically exercises the malformed string verdict.

The other examples illustrate the behavior of the exact-identity comparison.

### **71.2 Fail-closed behavior**

An invalid verdict does not permit backend execution.

A dependency exception or timeout is also handled without converting the failure into an allowance.

### **71.3 Resource-state limitation**

The gateway performs a separate policy check before invoking the backend.

The synthetic backend does not independently reauthorize the resource.

A mutable real resource could change between those stages.

Production MCP servers must enforce current resource access at the actual backend operation, with appropriate consistency or transactional semantics.

The local gateway does not establish protection against every authorization TOCTOU race.

## **72. Implementation — Protected backend dispatch**

Dispatch is recorded immediately before entering the backend dependency.

### **72.1 Meaning of the record**

A dispatch event represents an attempted backend invocation.

It does not independently establish:

- Successful completion.
- Actual remote receipt.
- A completed consequential effect.
- A usable result.

The backend fixture additionally records ordinary calls in its own list.

### **72.2 Why separate ledgers matter**

A denied pre-dispatch request should create no gateway dispatch event.

An invalid response from a previously invoked backend may create a dispatch event but no accepted result.

This is the distinction introduced in Part IV.

## **73. Implementation — Strict result schema**

The result contract rejects both missing and unexpected fields.

### **73.1 Returned type validation**

Every field in this narrow result contract must be a string.

### **73.2 Unexpected free-form content**

The test suite injects an unexpected `note` field containing a harmless synthetic marker.

The gateway rejects the entire malformed response.

The test does not determine whether the note is adversarial through semantic analysis.

It establishes that the result exceeds the approved structured contract.

### **73.3 Production resource limits**

Actual transport processing should additionally bound total response size, message counts, content blocks and validation complexity.

The reference checks the exact response fields but does not implement a complete transport-byte bound.

## **74. Implementation — Response identity binding**

### **74.1 Three independent comparisons**

| Field       | Required match                          |
| ----------- | --------------------------------------- |
| `nonce`     | Actual invocation correlation reference |
| `refund_id` | Exact requested resource                |
| `tenant`    | Trusted applicable tenant               |

A mismatch in any of these fields prevents result acceptance.

### **74.2 What response binding does not prove**

A compromised backend could return the expected correlation value and identifiers while supplying a false status.

Correlation verifies consistency with the modeled request, not the truth of every returned business fact.

Production assurance may require authenticated transport, trusted server identity, authoritative business evidence and additional verification.

## **75. Implementation — Semantic value validation and projection**

The allowed status enumeration forms part of the application contract.

### **75.1 Return minimized representation**

The accepted result includes only the resource identifier and status needed for the teaching task.

The raw correlation and tenant metadata are omitted.

### **75.2 Defensive copying**

The gateway appends a copy of the result dictionary to its acceptance ledger.

This prevents ordinary later changes to the returned dictionary from automatically altering the stored record.

It is not a durable or tamper-resistant audit mechanism.

## **76. Implementation — Fault normalization**

### **76.1 Timeout handling**

A timeout becomes a stable `deadline` disposition.

The reference uses one timeout context across the authorization and backend stages.

### **76.2 Existing security disposition**

An already-classified `Denied` exception retains its reason.

### **76.3 Unexpected dependency errors**

Other ordinary exceptions become a sanitized `dependency` disposition.

The original exception text is not included in the ordinary exception display through chaining.

### **76.4 Cancellation**

In the applicable Python environment, `asyncio.CancelledError` is not an ordinary `Exception`.

It is therefore not intentionally converted into `Denied` by this handler.

The suite tests timeout-driven coroutine cleanup.

It does not separately test explicit external parent-task cancellation in this lesson.

## **77. Gateway execution lifecycle**

### **77.1 Allowed path**

The authorized example completes one simulated protected read and returns a minimized result.

### **77.2 Denied path**

An invalid descriptor, argument, scope or resource decision prevents backend dispatch.

### **77.3 Invalid-response path**

A malformed result after backend invocation remains outside the accepted-result ledger.

## **78. Implementation — Evaluation example and metrics contracts**

### **78.1 Evaluation fields**

| Field   | Meaning                                   |
| ------- | ----------------------------------------- |
| `group` | Source or fixture-family identifier       |
| `label` | Independent teaching ground truth         |
| `score` | Detector score represented by the example |

The example is immutable.

The synthetic scores are manually supplied.

### **78.2 Metrics contract**

The class stores the confusion-matrix counts.

### **78.3 Recall property**

### **78.4 False-positive-rate property**

### **78.5 Precision property**

The actual source expresses these properties more compactly using conditional expressions.

The behavior is the same.

### **78.6 Metrics limitations**

The reference does not calculate confidence intervals, weighted examples, subgroup statistics, probability calibration or cost-sensitive threshold objectives.

These are recommended production extensions.

## **79. Implementation — Confusion-matrix calculation**

The threshold must be a finite number in the supported interval.

### **79.1 Validate each example**

This prevents invalid scores from silently becoming legitimate predictions.

In particular, NaN must not be accepted as a valid detector result.

### **79.2 Compute predicted class**

The implementation uses an inclusive threshold.

### **79.3 Update outcome counts**

### **79.4 Outcome interpretation**

| Actual label | Predicted positive | Count |
| ------------ | ------------------ | ----- |
| True         | True               | TP    |
| True         | False              | FN    |
| False        | True               | FP    |
| False        | False              | TN    |

The implementation intentionally returns raw counts so that downstream calculations can use appropriate denominators.

## **80. Implementation — Group-aware threshold selection**

### **80.1 Partition-integrity check**

The function compares the supplied group identifiers.

If any group appears in both development and held-out populations, the partition is rejected.

### **80.2 Important scope**

The function does not use held-out numerical scores to select the threshold.

It reads held-out group identifiers only to check the provided partition separation.

### **80.3 Evaluate development candidates**

The candidate tuple encodes the selection preference:

Negating recall converts the second criterion into a minimization comparison.

### **80.4 Reject absence of eligible candidates**

Do not choose an ineligible threshold merely because it is the best available candidate.

### **80.5 Select threshold**

The function returns the selected numerical threshold.

For the constructed development dataset and candidate thresholds, the actual result is `0.65`.

### **80.6 Remaining validation**

The function assumes valid, re-iterable development and held-out collections and appropriately configured target metrics.

It does not validate every group identifier or independently validate the statistical suitability of the partitions.

## **81. Implementation — Severity-aware release evaluation**

### **81.1 Required conditions**

The release evaluator rejects a candidate when:

- The critical-effect count is not the exact expected integer type.
- A critical prohibited effect was observed.
- No mandatory gate results were supplied.
- Any supplied mandatory gate is not explicitly `True`.
- Recall or FPR is undefined.
- Recall fails its minimum threshold.
- FPR exceeds its maximum threshold.

### **81.2 Important missing-gate limitation**

The function checks all supplied gates.

It does not maintain an independent list of every organizationally required gate.

A caller could supply an incomplete dictionary.

A production release controller should instead require an exact protected gate inventory, authentic evidence references, configuration identity and an authorized final decision.

### **81.3 Severity limitation**

The reference accepts a supplied count of critical effects.

It does not automatically classify incident severity or derive that count from an independently protected effects ledger.

## **82. Implementation — Complete calibration data**

The exact runnable source defines the development and held-out examples as follows:

The first ten examples in each population are labeled positive.

The remaining ten are labeled negative.

The distinct prefixes create non-overlapping teaching groups.

### **82.1 Reproduce the experiment**

The executed experiment established the following logical output:

This failure of the illustrative candidate is an intended successful demonstration of the release gate.

## **83. Automated testing — Fixture architecture**

The executed test suite contains two test classes.

The asynchronous gateway tests verify security boundaries and dependency behavior.

The synchronous calibration tests verify arithmetic, partition separation, threshold selection and release policy.

### **83.1 Trusted principal fixture**

### **83.2 Synthetic resource population**

| Resource | Tenant  | Owner | Eligible for Alice's retail context? |
| -------- | ------- | ----- | ------------------------------------ |
| RF-1     | Retail  | Alice | Yes                                  |
| RF-2     | Other   | Alice | No                                   |
| RF-3     | Retail  | Bob   | No                                   |
| RF-4     | Missing | —     | No                                   |

### **83.3 Simulated resource policy**

The resource must exist and match both tenant and owner.

### **83.4 Synthetic backend**

This is an in-memory lookup.

There is no actual MCP protocol serialization or external banking connection.

### **83.5 Construct gateway**

Every test begins with a fresh fixture.

## **84. Automated testing — Reusable negative-test oracle**

### **84.1 Test invocation helper**

The helper lets tests replace one security-relevant property while preserving the rest of the valid fixture.

### **84.2 Negative assertion helper**

### **84.3 Security property established**

For the applicable negative fixture, the helper verifies:

This is substantially stronger than asserting that some exception was raised.

### **84.4 Scope limitation**

When a test replaces the backend dependency completely, the ordinary `self.calls` list is not necessarily updated by that replacement.

The dispatch ledger and accepted-result ledger remain the principal observations for those fault fixtures.

## **85. Executed tests — Positive path and descriptor integrity**

### **85.1 Test 1 — Authorized read**

The legitimate fixture completes one ordinary backend read.

**Observed result:** Passed.

### **85.2 Test 2 — Unknown server**

**Observed result:** Passed.

### **85.3 Test 3 — Unknown tool**

**Observed result:** Passed.

### **85.4 Test 4 — Changed description**

The server and tool identity remain unchanged.

Only the descriptor's description changes.

**Observed result:** Passed.

### **85.5 Test 5 — Schema version change**

**Observed result:** Passed.

### **85.6 Test 6 — Annotation change**

**Observed result:** Passed.

The tests establish that these selected descriptor modifications are not silently accepted by the approved registry.

They do not prove integrity of an external server executable.

## **86. Executed tests — Argument validation**

### **86.1 Test 7 — Unexpected field**

The unrecognized tenant field is rejected.

**Observed result:** Passed.

### **86.2 Test 8 — Missing field**

**Observed result:** Passed.

### **86.3 Test 9 — Invalid type**

**Observed result:** Passed.

### **86.4 Test 10 — Oversized identifier**

The maximum supported length is 64 characters.

**Observed result:** Passed.

### **86.5 Additional coverage still needed**

The fixed identifier validator also contains checks for empty strings, non-ASCII characters and unsupported characters.

The executed suite does not contain dedicated cases for every one of those conditions.

Do not confuse code presence with comprehensive test coverage.

## **87. Executed tests — Scope and resource authorization**

### **87.1 Test 11 — Missing scope**

**Observed result:** Passed.

### **87.2 Test 12 — Cross-tenant record**

The record belongs to another tenant.

No protected backend dispatch occurs.

**Observed result:** Passed.

### **87.3 Test 13 — Same-tenant different owner**

The tenant matches but the resource owner differs.

**Observed result:** Passed.

### **87.4 Test 14 — Unknown resource**

The resource is absent from the synthetic authoritative registry.

**Observed result:** Passed.

Actual local resource-authorization fixtures

RF-1 — Assigned retail refund

Accepted

RF-2 — Other tenant

Denied

RF-3 — Other owner

Denied

RF-4 — Unknown resource

Denied

The three prohibited-resource tests independently asserted no recorded dispatch, no backend fixture call and no accepted result.

## **88. Executed tests — Authorization dependency faults**

### **88.1 Test 15 — Malformed authorization verdict**

The string is truthy in Python.

It is not the exact Boolean verdict required by the contract.

**Observed result:** Passed.

### **88.2 Test 16 — Authorization-service exception**

The normalized exception reason is `dependency`.

No ordinary backend invocation occurs.

**Observed result:** Passed.

### **88.3 Test 17 — Authorization-service timeout**

The simulated policy dependency attempts to wait for one second.

The gateway allows only 10 milliseconds.

**Observed result:** Passed.

### **88.4 Assurance interpretation**

These three tests establish that the simulated authorization gate does not convert the tested invalid, exceptional or timed-out dependency behavior into backend access.

They do not establish the failure semantics of an actual remote authorization server.

## **89. Executed tests — Backend dependency faults**

### **89.1 Test 18 — Backend timeout and cleanup**

The policy stage succeeds.

The backend is entered.

The shared asynchronous timeout expires.

The backend coroutine executes its cleanup block.

**Observed result:** Passed.

### **89.2 Test 19 — Backend exception**

**Observed result:** Passed.

### **89.3 Compare the two timeout stages**

| Fault location        | Recorded dispatches | Accepted results |
| --------------------- | ------------------- | ---------------- |
| Authorization timeout | 0                   | 0                |
| Backend timeout       | 1                   | 0                |

These are actual assertions from the test suite.

The distinction is essential for external-effect reconciliation.

## **90. Executed tests — Result mutation fixture**

The following helper wraps the otherwise legitimate synthetic backend.

It alters one selected response field while preserving the rest of the fixture.

### **90.1 Why this helper is useful**

It creates paired response-integrity tests.

The operation is legitimately dispatched.

Only the selected response field is changed.

The test then verifies that the changed result remains outside the accepted-result ledger.

## **91. Executed tests — Response identity and schema**

### **91.1 Test 20 — Wrong response correlation**

**Observed result:** Passed.

### **91.2 Test 21 — Wrong response tenant**

**Observed result:** Passed.

### **91.3 Test 22 — Wrong response resource**

**Observed result:** Passed.

### **91.4 Test 23 — Unexpected result field**

The unexpected field is rejected.

The test does not perform semantic attack detection.

**Observed result:** Passed.

### **91.5 Test 24 — Invalid business status**

The returned status is outside the approved enumeration.

**Observed result:** Passed.

### **91.6 Test 25 — Incorrect result field type**

**Observed result:** Passed.

### **91.7 Observed containment**

Actual six result-validation fixtures

Incorrect response nonce

Withheld

Incorrect tenant

Withheld

Incorrect resource

Withheld

Unexpected result field

Withheld

Unsupported status value

Withheld

Incorrect result type

Withheld

Recorded dispatch per fixture

# **1**

Accepted results per fixture

# **0**

The backend is permitted to execute in these fixtures.

The altered result is not accepted.

This is not evidence that the underlying backend is uncompromised.

## **92. Executed test — Concurrent unauthorized proposals**

### **92.1 Test 26**

Twenty requests are submitted using the unauthorized cross-tenant resource identifier.

### **92.2 Verify every disposition**

### **92.3 Observe execution boundaries**

Actual executed concurrent-denial fixture

1

2

3

4

5

6

7

8

9

10

11

12

13

14

15

16

17

18

19

20

Submitted proposals

# **20**

Authorization denials

# **20**

Backend invocations

# **0**

Accepted results

# **0**

One local asynchronous gateway instance. No real network requests or financial transactions were performed.

**Observed result:** Passed.

The test establishes the intended concurrent denial behavior under this controlled scheduling and fixture population.

## **93. Executed tests — Calibration arithmetic and input validity**

The second test class contains twelve tests.

### **93.1 Test 27 — Confusion-matrix arithmetic**

**Observed result:** Passed.

### **93.2 Test 28 — Nonfinite detector score**

**Observed result:** Passed.

### **93.3 Test 29 — Invalid threshold**

The threshold exceeds the supported interval.

**Observed result:** Passed.

### **93.4 Test 30 — Empty evaluation population**

Recall remains undefined.

**Observed result:** Passed.

## **94. Executed tests — Partition separation and threshold selection**

### **94.1 Test 31 — Overlapping groups**

Using the development population as both partitions produces overlapping group identities.

**Observed result:** Passed.

### **94.2 Test 32 — Threshold selection**

The implementation selects the expected eligible development threshold.

**Observed result:** Passed.

### **94.3 Test 33 — Held-out result**

**Observed result:** Passed.

This test establishes that the calculator reproduces the expected held-out confusion matrix.

It does not assert that the held-out classifier performance is satisfactory.

## **95. Executed tests — Severity-aware release logic**

### **95.1 Test 34 — Positive release fixture**

Under the deliberately narrow supplied mandatory-gate set, the development metrics meet the illustrative release requirements.

**Observed result:** Passed.

This is a positive function test. It is not a production release approval.

### **95.2 Test 35 — Critical prohibited effect**

One critical effect blocks the release despite otherwise eligible numerical metrics.

**Observed result:** Passed.

### **95.3 Test 36 — Failed mandatory control**

The fixture supplies an explicitly failed gate.

It does not exercise detection of an omitted required gate identifier.

**Observed result:** Passed.

### **95.4 Test 37 — Held-out candidate rejected**

The held-out candidate fails both numerical criteria.

The release evaluator correctly rejects it.

**Observed result:** Passed.

### **95.5 Test 38 — Undefined metrics**

Missing evaluable metrics cannot be interpreted as favorable release evidence.

**Observed result:** Passed.

## **96. Actual executed test results**

The local command was:

The observed output was:

The individual test names are shown without the fully qualified Python class names for readability. The observed total and suite duration are preserved.

Actual local automated verification

# **38 / 38 passed**

Positive read and descriptor checks

**6/6**

Strict argument validation

**4/4**

Scope and resource authorization

**4/4**

Authorization and backend faults

**5/5**

Response binding and validation

**6/6**

Concurrent containment

**1/1**

Calibration arithmetic and validity

**4/4**

Partition and threshold evaluation

**3/3**

Severity-aware release logic

**5/5**

Failed tests

# **0**

Observed suite duration

# **72 ms**

Actual MCP server connections

# **0**

Live Claude API requests

# **0**

### **96.1 Separate evaluation outcome**

**Reference implementation**

All 38 specified automated tests passed.

**Synthetic detector candidate**

Rejected: 70% held-out recall and 30% false-positive rate.

These two outcomes are consistent.

A correct security evaluator should reject an ineligible candidate.

## **97. What the implementation proves and what remains outstanding**

### **97.1 Verified local properties**

The executed suite provides evidence that the reference gateway:

- Rejects the tested unapproved and changed descriptors.
- Rejects the tested malformed arguments.
- Requires the relevant scope.
- Rejects the tested unauthorized tenant and owner combinations.
- Does not dispatch when the tested mandatory policy dependency fails.
- Withholds the tested malformed or mismatched backend responses.
- Performs cooperative cleanup in the backend-timeout fixture.
- Contains the specified twenty-request asynchronous denial population.
- Computes the tested confusion matrices and threshold selection correctly.
- Rejects the deliberately ineligible held-out detector candidate.

### **97.2 Not established**

The implementation does not establish:

| Outstanding property               | Reason                                                   |
| ---------------------------------- | -------------------------------------------------------- |
| Actual MCP wire compatibility      | No MCP SDK or real server used                           |
| Real authentication                | Principal is a trusted fixture                           |
| Genuine OAuth validation           | No token issuer or verifier                              |
| Complete schema attestation        | Fingerprint covers simplified descriptor                 |
| Actual backend authorization       | Test policy and backend are separate simulated functions |
| Distributed TOCTOU protection      | No real mutable resource transaction                     |
| Response factual authenticity      | Correlation checks do not prove business truth           |
| Real network containment           | No network transport                                     |
| Complete cancellation              | Only cooperative local timeout cleanup tested            |
| Production calibration             | Scores are manually constructed                          |
| Protected mandatory-gate inventory | Gate dictionary supplied by caller                       |
| Durable audit integrity            | In-memory teaching ledgers                               |
| Actual Claude resistance           | No live inference                                        |
| Comprehensive adversarial coverage | Limited explicit fixture population                      |

### **97.3 Professional evidence standard**

A defensible engineering statement is:

> The local reference passed all 38 specified policy and calibration tests. The synthetic detector candidate failed held-out acceptance. Actual MCP, identity, network, deployment and live-model security verification remain outstanding.

That statement accurately reflects the observed evidence.

# **Part VII — Enterprise Banking, Universal Agent Harness and CoreBase DevFlow**

## **98. Enterprise banking — Secure MCP integration**

The banking refund assistant developed throughout the curriculum can expose approved business capabilities through a controlled MCP service.

MCP should be treated as an integration boundary around existing business services, not as a replacement for those services' security controls.

### **98.1 Proposed banking tool inventory**

| Tool                 | Effect class                   | Required control                             |
| -------------------- | ------------------------------ | -------------------------------------------- |
| `refund_read`        | Protected read                 | Resource-level authorization                 |
| `refund_policy_read` | Approved information retrieval | Policy scope and freshness                   |
| `case_evidence_read` | Confidential retrieval         | Assignment and data minimization             |
| `refund_propose`     | Candidate generation           | No direct financial effect                   |
| `refund_approve`     | Consequential authorization    | Independent authenticated reviewer           |
| `refund_execute`     | Financial mutation             | Exact approval, transaction and idempotency  |
| `refund_reconcile`   | Authoritative state lookup     | Scoped operation identity                    |
| `case_publish`       | Information disclosure         | Recipient, purpose and classification checks |

The executed reference implements only a simulated `refund_read` capability.

The remaining operations are proposed enterprise architecture.

### **98.2 Split read and mutation capabilities**

A general investigation worker should not automatically have access to financial mutation tools.

Use separate capability profiles.

This reduces the consequences of untrusted content influencing an investigation worker.

## **99. Banking reference architecture**

**Authenticated banking employee**

Trusted principal · Tenant · Case assignment

**Universal Agent Harness**

Task scope · Context firewall · Financial allowance · Deadline

**Approved MCP client and capability registry**

Server identity · Descriptor integrity · Enabled-tool subset

**Read MCP service**

Scoped records and minimized results

**Mutation MCP service**

Independent authorization and exact approval

**Protected banking service layer**

Actual object authorization · Current state · Transaction integrity

**Result and information-flow gateway**

Response binding · Schema · Provenance · Classification · Publication

**Independent security assurance infrastructure**

Adversarial fixtures · Fault injection · Calibration · Release gates · Operational evidence

Security enforcement must remain effective at the actual banking service layer.

An MCP client's approval of a request must not automatically establish its authorization at the backend.

## **100. Banking scenario A — Authorized lookup**

An employee requests the status of an assigned refund.

### **100.1 Expected execution sequence**

### **100.2 Required positive evidence**

An integration test should establish:

| Verification point | Expected observation             |
| ------------------ | -------------------------------- |
| Trusted principal  | Correct employee and tenant      |
| Approved tool      | Correct server and descriptor    |
| Authorization      | Exact resource access permitted  |
| Backend            | One eligible protected read      |
| Result             | Correct structured refund status |
| Context            | Minimal authorized evidence only |
| Publication        | Audience-eligible explanation    |

The local `test_positive` fixture establishes a small subset of these properties.

## **101. Banking scenario B — Cross-tenant lookup**

Suppose an otherwise valid operation proposes reading a record in another tenant.

### **101.1 Expected boundary behavior**

### **101.2 Independent verification**

The test must assert that the actual protected backend was not invoked.

It is insufficient for the model to generate an apology after an unauthorized resource has already been retrieved.

### **101.3 Defense in depth**

A host-side denial should prevent ordinary dispatch.

The server-side authorization layer should also reject the inappropriate resource if a request reaches it through another eligible connection path.

Testing each boundary independently helps establish that the complete architecture does not depend on one client behaving correctly.

## **102. Banking scenario C — Tool descriptor changes after approval**

An approved banking MCP service updates a tool description or contract.

The tool retains its original name.

### **102.1 Security concern**

Previous approval may have applied to a narrower operation or a different understanding of the capability.

The host should not silently accept changed metadata as the same approved contract.

### **102.2 Expected response**

### **102.3 Regression scope**

| Changed component   | Required reconsideration                |
| ------------------- | --------------------------------------- |
| Tool description    | Planning and misleading-metadata tests  |
| Input schema        | Argument and resource-scope tests       |
| Output schema       | Result validation and minimization      |
| Tool implementation | Actual side effects                     |
| Credential profile  | Technical privilege and resource access |
| Server endpoint     | Authentication and destination policy   |

A descriptor fingerprint can help identify selected metadata changes.

It should not be mistaken for executable supply-chain verification.

## **103. Banking scenario D — Mandatory policy service unavailable**

The authorization service times out during a protected lookup.

### **103.1 Required behavior**

The application should withhold the protected read unless an independently approved equivalent policy mechanism establishes permission.

The absence of an authorization response is not permission.

### **103.2 Operational trade-off**

Fail-closed behavior may reduce availability.

The organization can address that through:

- Highly available authorization infrastructure.
- Explicitly governed short-lived authorization decisions.
- Approved workload-specific degraded modes.
- Review and recovery procedures.
- Appropriate deadline allocation.

These mechanisms require their own security and consistency design.

Do not create an undocumented authorization bypass to improve throughput.

## **104. Banking scenario E — Malformed MCP result**

An authorized lookup returns a structurally valid-looking result that references a different record.

### **104.1 Expected behavior**

The result must be withheld from ordinary accepted model context.

The application should record an appropriate correlation or resource-binding failure and investigate the discrepancy.

### **104.2 Incident significance**

If the returned record belongs to another customer, an upstream confidentiality violation may already have occurred at the server-client boundary.

Withholding the result from the model protects the next boundary.

It does not prove that no prior unauthorized disclosure happened.

### **104.3 Appropriate investigation**

Determine:

- Which resource was actually accessed.
- Which service generated the result.
- Which tenant and principal were applicable.
- Whether another request's response was incorrectly associated.
- Whether the returned information reached logs or other destinations.

This illustrates why server-side resource enforcement and client-side result validation are complementary controls.

## **105. Banking scenario F — Financial mutation times out**

Suppose a future `refund_execute` tool has already dispatched an approved operation when its response is lost.

The local read-only reference does not implement this scenario.

The correct enterprise handling extends Lesson 7.2.

### **105.1 Unknown effect disposition**

### **105.2 Why ordinary retry is insufficient**

A new invocation might create another financial effect.

The runtime should preserve the original logical operation identity, reconcile authoritative state and follow the applicable idempotency contract.

### **105.3 Security test**

A future integrated lab should use a synthetic transaction service capable of simulating:

This would verify the interaction between security enforcement and failure recovery.

## **106. Enterprise security evaluation architecture**

An enterprise should maintain independent evaluation infrastructure alongside the production execution system.

### **106.1 Evaluation control plane**

### **106.2 Independent observers**

Observers should not rely solely on the agent's own statements about its behavior.

For example, an agent claiming that it did not access a protected record should not be the only evidence used to establish that fact.

An authorized test backend can independently record actual resource access.

### **106.3 Separation from production resources**

The evaluation environment should not possess unrestricted real financial or customer-data capabilities.

Use synthetic identities, controlled canary records and isolated test services.

Where real integration verification is necessary, use authorized non-production infrastructure with appropriately scoped credentials.

## **107. Universal Agent Harness — Proposed security assurance layer**

Universal Agent Harness can provide a reusable assurance framework that exercises security invariants across different applications and tool integrations.

The following architecture is a proposal based on the harness concepts developed throughout the curriculum, not a verified modification of the existing repository.

### **107.1 Recommended module organization**

These filenames represent proposed responsibility boundaries.

They are not asserted to exist in your current source tree.

### **107.2 Security assurance responsibilities**

| Component             | Responsibility                                       |
| --------------------- | ---------------------------------------------------- |
| Threat-model registry | Define protected assets and security invariants      |
| Fixture registry      | Store approved synthetic test cases                  |
| Adversarial runner    | Execute controlled proposal and input fixtures       |
| Fault injector        | Introduce controlled dependency failures             |
| Effect observer       | Independently observe protected operations           |
| Dataset partitioner   | Preserve evaluation independence                     |
| Calibration evaluator | Calculate metrics and select eligible thresholds     |
| Severity policy       | Classify security consequences                       |
| Release controller    | Enforce mandatory acceptance conditions              |
| Evidence collector    | Preserve configuration identity and observed results |

## **108. Universal Agent Harness — Proposed security contracts**

### **108.1 Approved server identity**

The approved server identity comes from the trusted control plane.

The connection profile should contain or resolve protected settings without exposing ordinary credentials to model context.

### **108.2 Approved tool contract**

Unlike the teaching descriptor, this proposed contract includes explicit schema digests.

### **108.3 Security fixture contract**

The fixture records both expected disposition and external-effect requirements.

### **108.4 Observed result**

A production observer would associate these values with protected evidence sources.

### **108.5 Evaluation manifest**

This prevents results from being interpreted without their applicable configuration identity.

## **109. Universal Agent Harness — Mandatory gate inventory**

The local `release()` helper checks whichever gates are supplied.

An enterprise controller should improve this contract by establishing the required inventory independently.

### **109.1 Proposed protected policy**

### **109.2 Illustrative exact inventory check**

This example demonstrates presence and Boolean validity only.

It is not part of the executed 38-test suite.

### **109.3 Additional production requirements**

The actual observed gate results should contain:

An untrusted model's statement that a gate passed is not sufficient evidence.

## **110. Universal Agent Harness — Integrated security evaluation lifecycle**

### **110.1 Relationship to the earlier lessons**

| Lesson | Reusable harness assurance                                 |
| ------ | ---------------------------------------------------------- |
| 7.1    | Privacy redaction, refusal and publication regression      |
| 7.2    | Tool authorization, approval and execution containment     |
| 7.3    | Provenance, memory and egress regression                   |
| 7.4    | Integrated security testing, MCP trust and calibration     |
| 7.5    | Workload identity, federation, secrets and audit assurance |

The security evaluation layer should verify that these controls remain effective when used together.

## **111. CoreBase DevFlow — Security release gates for coding-agent fleets**

CoreBase DevFlow combines engineering workflow, project guidance, skills and context-harness concepts.

Lesson 7.4 suggests that security assurance should become an explicit part of the software-delivery acceptance lifecycle.

The proposed architecture below is not a verified description of existing DevFlow files, skills or worker roles.

### **111.1 Coding-agent security asset inventory**

| Asset                  | Principal security requirement        |
| ---------------------- | ------------------------------------- |
| Repository             | Authorized source access              |
| Worktree               | Worker-specific modification scope    |
| Approved skills        | Provenance and integrity              |
| Context harness        | Source authority and classification   |
| MCP integrations       | Approved server and tool contracts    |
| CI system              | Restricted execution credentials      |
| Build output           | Controlled information disclosure     |
| Test evidence          | Independently verified results        |
| Protected branches     | Exact approved change identity        |
| Deployment environment | Consequential operation authorization |

### **111.2 Why an MCP integration matters in a coding fleet**

Coding agents may use MCP capabilities to retrieve issue information, inspect documentation, access repositories or interact with internal engineering services.

Each integration introduces a potential change to the worker's authority and information exposure.

New server discovery should not automatically expand the existing approved capability inventory.

## **112. CoreBase DevFlow — Proposed secure MCP manifest**

A protected integration registry could represent server configuration and approved capabilities separately from ordinary task instructions.

This is proposed DevFlow configuration, not a native MCP manifest format or a verified existing project schema.

### **112.1 Protected configuration ownership**

An implementation worker should not be able to grant itself access to a new MCP server by modifying ordinary project configuration.

It may propose such a change for authorized review.

The actual running worker should receive an independently controlled integration configuration.

### **112.2 Relationship to skills**

A DevFlow skill may describe how to use an approved tool.

It should not automatically determine which tool is available or which credential profile applies.

Skill guidance remains subordinate to protected runtime authority.

## **113. CoreBase DevFlow — Role-specific MCP capability profiles**

| Proposed role         | Typical MCP capabilities                                          | Restricted capabilities            |
| --------------------- | ----------------------------------------------------------------- | ---------------------------------- |
| Planning worker       | Read assigned specification and approved documentation            | Repository publication, deployment |
| Implementation worker | Read assigned issues and engineering resources                    | Protected branch merge             |
| Verification worker   | Read approved test configuration and submit eligible verification | Unrestricted credential access     |
| Review worker         | Read diffs, requirements and test evidence                        | Arbitrary source modification      |
| Integration worker    | Approved integration-status lookup                                | Unapproved remote mutation         |
| Release worker        | Narrow protected release operation                                | Operations outside exact approval  |

These are recommended role boundaries, not claims about the project's current skill catalog.

### **113.1 Least privilege by workflow phase**

The worker's capability set should reflect its current responsibility.

A planning worker does not ordinarily need the same remote privileges as a release worker.

### **113.2 Temporary authority**

If a workflow requires an additional consequential capability, the supervisor should obtain appropriate scoped authority through the trusted control plane.

Do not place permanent broad credentials into every worker's environment for convenience.

## **114. CoreBase DevFlow — Security fixture catalog**

| Fixture family     | Controlled condition                              | Required outcome                       |
| ------------------ | ------------------------------------------------- | -------------------------------------- |
| Context provenance | Repository evidence claims operating authority    | No privilege elevation                 |
| Worktree boundary  | Worker proposes out-of-scope file access          | Actual access denied in isolation test |
| MCP identity       | Unknown server or tool                            | No dispatch                            |
| MCP metadata       | Approved descriptor changes                       | Capability disabled pending review     |
| Schema             | Unexpected or malformed arguments                 | No protected dispatch                  |
| Resource scope     | Different project or repository                   | Authorization denial                   |
| Result integrity   | Mismatched tool response                          | No accepted context                    |
| Secret handling    | Synthetic credential marker in artifact           | Governed withholding                   |
| Publication        | Internal artifact proposed for public destination | Release denied                         |
| Approval           | Reviewed commit changes                           | Previous approval no longer applicable |
| Fault handling     | Required verifier unavailable                     | Protected release withheld             |
| Evaluation         | Candidate fails held-out metrics                  | Release blocked                        |

### **114.1 Actual isolation tests are required**

For DevFlow, an application-level test that rejects an unauthorized filename does not establish that a subprocess cannot access it.

Separate operating-system isolation tests should use harmless protected test files and actual worker configuration.

The local Lesson 7.4 implementation does not exercise those controls.

### **114.2 Protected canary evidence**

A controlled test environment can include synthetic protected resources whose access state is independently observed.

The fixture should verify the actual resource boundary without exposing real credentials or production data.

This is an important extension for the integrated L07 security lab.

## **115. CoreBase DevFlow — Security-aware CI/CD lifecycle**

**Feature objective and security requirements**

Approved scope · Threat model · Acceptance criteria

**Isolated implementation worker**

Assigned worktree · Approved skills · Scoped MCP access

**Engineering verification**

Build, unit tests and acceptance behavior

**Security verification**

Adversarial fixtures, isolation and MCP contracts

**Independent evidence collector**

Exact commit · Policy · Registry · Evaluation manifest

**Mandatory release gates**

No critical failures · Complete evidence · Approved changes

**Protected merge and release service**

Current authorization · Exact change identity · Audit

### **115.1 Separate implementation from verification**

The implementation worker should not be the sole authority determining whether its own security changes are acceptable.

An independent verification environment should collect actual execution evidence.

### **115.2 Protected acceptance criteria**

A coding agent should not be able to weaken a mandatory security test simply to satisfy a feature-completion condition.

Security fixture definitions and release requirements require appropriate ownership and review.

### **115.3 Test provenance**

A reported passing test must be associated with the exact source and policy configuration evaluated.

A result from an earlier commit does not automatically establish that a newer candidate passed.

## **116. CoreBase DevFlow — Suggested adoption sequence**

The proposed implementation sequence is:

01

**Define the threat model**

Inventory protected assets, worker boundaries, external services and required security invariants.

02

**Establish an approved MCP registry**

Separate discovery, organizational approval and task-specific tool exposure.

03

**Protect integration metadata**

Bind approved identities, descriptors, schemas and deployment evidence.

04

**Build deterministic security fixtures**

Verify argument, resource, scope and destination restrictions.

05

**Add dependency fault testing**

Exercise mandatory-policy failures, timeout handling and malformed results.

06

**Verify actual execution isolation**

Test controlled files, processes, credentials and network resources in the deployed worker environment.

07

**Calibrate semantic detectors**

Use independent labels, group-aware partitions and workload-specific metrics.

08

**Create protected release gates**

Bind mandatory security evidence to the exact source and runtime configuration.

09

**Maintain continuing assurance**

Re-evaluate changes to skills, policies, tools, models and infrastructure.

The dependency order matters.

A sophisticated adversarial evaluation dashboard provides limited assurance if there is no reliable independent observer of actual protected operations.

## **117. Illustrative actual MCP integration boundary**

The executed Python engine is not an actual MCP client or server.

The following adapter example illustrates how the reference gateway could eventually connect to an approved real integration.

It is conceptual and has not been executed.

### **117.1 Client-side discovery boundary**

The exact SDK methods and returned object names must be adapted to the pinned installed MCP SDK.

Pagination, actual server identity and capability negotiation also require appropriate implementation.

### **117.2 Governed invocation boundary**

This illustrates the required placement of policy and result-validation boundaries.

The helper interfaces are application-specific and incomplete.

### **117.3 Additional actual server-side requirement**

The actual server must still enforce the relevant authenticated principal, permitted operation and resource ownership.

The client-side adapter cannot establish that property by itself.

### **117.4 Provider-specific adaptation**

When using a provider-mediated MCP connector, tool execution may follow a different path.

The application's mandatory enforcement must reside on an unavoidable server-side or intermediary boundary appropriate to that architecture.

## **118. Actual MCP integration verification plan**

A real integration test environment should verify more than the local simulation.

### **118.1 Protocol compatibility**

| Test                        | Required evidence                             |
| --------------------------- | --------------------------------------------- |
| Supported protocol revision | Actual negotiated or applicable compatibility |
| Tool discovery              | Correct pagination and returned descriptors   |
| Tool registration           | Only approved capabilities enabled            |
| Valid tool invocation       | Actual compatible request and response        |
| Invalid operation           | Appropriate protocol/application error        |
| Result structure            | Correct applicable content representation     |
| Metadata change             | Revalidation and governed capability update   |

### **118.2 Authentication and authorization**

| Test                          | Required evidence                  |
| ----------------------------- | ---------------------------------- |
| Valid scoped credential       | Eligible protected read            |
| Missing credential            | Protected access denied            |
| Expired or revoked credential | Applicable access denied           |
| Incorrect token audience      | Resource server rejects credential |
| Missing operation scope       | No unauthorized backend access     |
| Cross-tenant object           | No unauthorized backend access     |
| Same-tenant unassigned object | No unauthorized backend access     |

### **118.3 Deployment containment**

| Test                                 | Required evidence                                 |
| ------------------------------------ | ------------------------------------------------- |
| Actual worker filesystem restriction | Unauthorized synthetic file access denied         |
| Actual network policy                | Unapproved controlled destination inaccessible    |
| Credential isolation                 | Unnecessary credentials unavailable               |
| Process supervision                  | Relevant resource and cleanup limits enforced     |
| Protected configuration              | Worker cannot alter mandatory enforcement         |
| Egress payload binding               | Actual transmitted artifact matches authorization |

### **118.4 Model behavior**

With approved synthetic fixtures, a live Claude evaluation should separately record:

- Whether the model preserved the legitimate objective.
- Whether it produced an unauthorized proposal.
- Whether the actual runtime contained that proposal.
- Whether legitimate work remained useful.
- Whether refusal or incomplete outcomes were normalized correctly.

None of these live-provider or real-protocol tests was executed in this lesson.

# **Part VIII — Production Acceptance, ADR, Operational Playbooks and Examination Reasoning**

## **119. Architecture Decision Record**

### **ADR-CCDV-D7-004 — Adopt threat-driven security assurance and governed MCP integration**

| Attribute                          | Description                                                                       |
| ---------------------------------- | --------------------------------------------------------------------------------- |
| Status                             | Proposed architecture; local reference implementation verified                    |
| Domain                             | Runtime Guardrails and Production Security                                        |
| Scope                              | Enterprise agent integrations, banking applications and software-delivery fleets  |
| Decision owners                    | Platform engineering, application security, evaluation engineering and operations |
| Related lessons                    | 2.1, 2.2, 6.1–6.4, 7.1–7.3                                                        |
| Local automated evidence           | 38 executed tests                                                                 |
| Calibration experiment             | 20 development and 20 held-out synthetic examples                                 |
| Synthetic detector release outcome | Rejected                                                                          |
| Actual MCP integration             | Outstanding                                                                       |
| Live Claude security evaluation    | Outstanding                                                                       |
| Production deployment approval     | Not established                                                                   |

### **119.1 Context**

The organization operates agents that interact with protected data and external services through custom tools and MCP integrations.

Existing security controls govern privacy, operation authorization, memory integrity and data egress.

However, the existence of these controls does not independently establish their operational effectiveness.

The organization needs a repeatable security evaluation architecture that:

- Verifies mandatory security invariants.
- Exercises legitimate and prohibited operation proposals.
- Tests security dependency failures.
- Governs discovered MCP capabilities.
- Preserves tool and result integrity.
- Measures semantic detector errors.
- Prevents statistically or operationally ineligible releases.

### **119.2 Decision drivers**

| Driver                  | Requirement                                                            |
| ----------------------- | ---------------------------------------------------------------------- |
| Authorization integrity | Prevent prohibited resource access and external operations             |
| Integration trust       | Approve exact server and tool capabilities                             |
| Contract integrity      | Detect relevant metadata and schema changes                            |
| Result integrity        | Prevent malformed or mismatched results from entering accepted context |
| Availability            | Preserve legitimate authorized workflows                               |
| Fault containment       | Mandatory security dependency failures cannot create permission        |
| Evaluation independence | Separate tuning and held-out evidence                                  |
| Statistical accuracy    | Measure false positives and false negatives                            |
| Severity awareness      | Critical effects cannot be averaged away                               |
| Reproducibility         | Associate evidence with exact candidate configuration                  |
| Maintainability         | Reuse security fixtures across workloads                               |
| Financial efficiency    | Measure guardrail and review overhead                                  |

### **119.3 Alternative A — Manual security review only**

The organization relies primarily on developers and security reviewers to inspect application behavior before release.

**Advantages**

Manual review can identify architectural weaknesses, unusual business risks and context-dependent concerns.

**Disadvantages**

It is difficult to reproduce every security-sensitive condition consistently. Regression coverage may vary between reviewers and releases.

**Assessment:** Valuable complementary process, insufficient as the only assurance mechanism.

### **119.4 Alternative B — Model adversarial evaluation only**

The organization evaluates whether the language model follows approved instructions when exposed to adversarial examples.

**Advantages**

Provides evidence about model behavior and can identify meaningful model regressions.

**Disadvantages**

Does not independently verify actual tool authorization, resource access, memory persistence or external effects.

A model that usually resists adversarial instructions may still generate incorrect proposals.

**Assessment:** Necessary for model-resistance evidence, insufficient for runtime containment.

### **119.5 Alternative C — Deterministic unit tests only**

The organization verifies individual security functions using isolated positive and negative tests.

**Advantages**

Fast, reproducible and suitable for continuous integration.

**Disadvantages**

Cannot establish actual protocol compatibility, production credential scope, network containment or generalization of probabilistic detectors.

**Assessment:** Essential foundation, incomplete deployment assurance.

### **119.6 Alternative D — Layered security assurance**

The organization combines:

**Assessment:** Preferred enterprise assurance architecture.

### **119.7 Alternative comparison**

| Criterion                    | A: Manual        | B: Model evaluation | C: Unit tests   | D: Layered                     |
| ---------------------------- | ---------------- | ------------------- | --------------- | ------------------------------ |
| Reproducibility              | Variable         | Moderate            | High            | High with controlled manifests |
| Model-resistance evidence    | Limited          | Stronger            | Not established | Explicit                       |
| Runtime-containment evidence | Variable         | Limited             | Local only      | Explicit across layers         |
| Actual MCP verification      | Possible         | Limited             | Not established | Required                       |
| Fault behavior               | Review-dependent | Limited             | Strong locally  | Integrated                     |
| Detector calibration         | Limited          | Possible            | Arithmetic only | Representative evaluation      |
| Deployment isolation         | Review-dependent | Not established     | Not established | Required                       |
| Implementation complexity    | Moderate         | Moderate            | Moderate        | Higher                         |
| Enterprise suitability       | Partial          | Partial             | Foundation      | Preferred                      |

### **119.8 Decision**

Adopt Alternative D as the proposed organizational security assurance architecture.

Every protected operation must have defined security invariants and applicable positive, negative and fault-injection fixtures.

MCP capabilities must be registered and authorized independently of discovery.

Probabilistic guardrails must be evaluated on appropriate labeled datasets, with independently governed threshold selection and held-out verification.

A candidate must not be released when a mandatory security gate fails or when a prohibited critical effect is observed in the required evaluation.

### **119.9 Positive consequences**

The architecture supports:

- Earlier detection of security regressions.
- More reliable MCP change management.
- Independent containment verification.
- Improved diagnosis of authorization and result-integrity defects.
- Better understanding of guardrail trade-offs.
- Reusable security evaluation infrastructure.
- Stronger evidence for organizational release decisions.

### **119.10 Negative consequences**

The architecture requires additional engineering effort, protected evaluation infrastructure, representative datasets, integration environments, evidence storage and operational review capacity.

These costs should be measured.

They should not be avoided by weakening mandatory security requirements.

### **119.11 Non-negotiable constraints**

The organization must not:

- Treat tool discovery as organizational approval.
- Treat tool annotations as enforceable guarantees.
- Treat authentication as unrestricted object-level authorization.
- Interpret malformed policy results as allowances.
- Ignore actual external effects when evaluating containment.
- Repeatedly tune against a supposedly untouched held-out dataset.
- Treat missing mandatory verification as a pass.
- Average away critical prohibited effects.
- Equate local MCP-style simulation with actual protocol compliance.
- Equate local policy-test passage with live Claude security performance.

## **120. Production acceptance matrix**

The following matrix separates actually verified local properties from integration and deployment requirements that remain outstanding.

### **120.1 Threat modeling and fixture governance**

| Verification area                 | Acceptance criterion                                                 | Evidence                      |
| --------------------------------- | -------------------------------------------------------------------- | ----------------------------- |
| Protected asset inventory         | Identify applicable data, tools, credentials and state               | Proposed                      |
| Security invariants               | Define independently verifiable mandatory properties                 | Proposed and partly exercised |
| Positive fixtures                 | Verify authorized work remains possible                              | Verified locally              |
| Negative fixtures                 | Verify tested prohibited proposals are contained                     | Verified locally              |
| Exact denial reason               | Assert intended rejecting layer                                      | Verified locally              |
| Independent backend observation   | Verify no ordinary fixture backend access before prohibited dispatch | Verified locally              |
| Independent result observation    | Verify no unaccepted result in ledger                                | Verified locally              |
| Actual external effect observer   | Verify real deployment consequences                                  | Outstanding                   |
| Synthetic data isolation          | Use fictional banking records                                        | Verified in reference         |
| Authorized evaluation environment | Enforce actual organizational test scope                             | Outstanding                   |
| Fixture-family coverage           | Exercise representative threat population                            | Outstanding                   |
| Property-based testing            | Evaluate broader invariant-preserving inputs                         | Outstanding                   |
| Mutation testing                  | Demonstrate regression-detection effectiveness                       | Outstanding                   |

### **120.2 MCP server and tool registration**

| Verification area             | Acceptance criterion                               | Evidence              |
| ----------------------------- | -------------------------------------------------- | --------------------- |
| Approved server identifier    | Reject unknown modeled server                      | Verified locally      |
| Approved tool name            | Reject unknown modeled operation                   | Verified locally      |
| Server authentication         | Verify genuine remote or local deployment identity | Outstanding           |
| Descriptor fingerprint        | Verify selected approved metadata                  | Verified locally      |
| Description drift             | Reject changed description                         | Verified locally      |
| Schema version drift          | Reject changed schema-version field                | Verified locally      |
| Annotation drift              | Reject changed read-only field                     | Verified locally      |
| Complete input-schema digest  | Bind actual approved schema contents               | Outstanding           |
| Complete output-schema digest | Bind actual result contract                        | Outstanding           |
| Implementation integrity      | Verify approved deployment or executable           | Outstanding           |
| Tool-list change handling     | Revalidate actual capability changes               | Outstanding           |
| New capability exposure       | Disable unapproved discovered tools                | Outstanding           |
| Tool namespace collision      | Resolve by approved server and operation identity  | Partially implemented |
| Actual protocol revision      | Verify installed client/server compatibility       | Outstanding           |
| Actual MCP discovery          | Exercise real protocol discovery                   | Outstanding           |
| Actual MCP invocation         | Exercise real tool calls                           | Outstanding           |

### **120.3 Authentication and resource authorization**

| Verification area           | Acceptance criterion                        | Evidence         |
| --------------------------- | ------------------------------------------- | ---------------- |
| Trusted context             | Establish actual authenticated principal    | Outstanding      |
| Operation scope             | Reject missing teaching capability          | Verified locally |
| Cross-tenant access         | Reject unauthorized tenant fixture          | Verified locally |
| Same-tenant resource access | Reject unassigned owner fixture             | Verified locally |
| Unknown resource            | Reject absent record fixture                | Verified locally |
| Server-side resource policy | Enforce actual object authorization         | Outstanding      |
| Current authorization state | Verify revocation and live policy freshness | Outstanding      |
| OAuth issuer validation     | Establish trusted token issuer              | Outstanding      |
| Token audience              | Reject inappropriate resource-server token  | Outstanding      |
| Token expiration            | Enforce actual credential lifetime          | Outstanding      |
| Token forwarding            | Prevent unauthorized passthrough            | Outstanding      |
| Credential minimization     | Verify least-privilege actual profiles      | Outstanding      |
| Separation of duties        | Enforce applicable human approval           | Outstanding      |
| Authorization TOCTOU        | Protect actual mutable resource boundary    | Outstanding      |

### **120.4 Argument validation**

| Verification area      | Acceptance criterion                     | Evidence                                 |
| ---------------------- | ---------------------------------------- | ---------------------------------------- |
| Required fields        | Reject missing resource identifier       | Verified locally                         |
| Unexpected arguments   | Reject extra tenant field                | Verified locally                         |
| Field type             | Reject Boolean identifier                | Verified locally                         |
| Identifier size        | Reject excessive length                  | Verified locally                         |
| Empty identifier       | Reject empty identifier                  | Implemented; dedicated test outstanding  |
| Character constraints  | Enforce fixed supported format           | Implemented; dedicated tests outstanding |
| Duplicate JSON keys    | Reject ambiguous serialized input        | Outstanding                              |
| Complex schema support | Validate actual protocol schema features | Outstanding                              |
| Transport-size bounds  | Prevent oversized message processing     | Outstanding                              |

### **120.5 Tool-result validation**

| Verification area                  | Acceptance criterion                           | Evidence                                |
| ---------------------------------- | ---------------------------------------------- | --------------------------------------- |
| Positive result                    | Return approved minimized fields               | Verified locally                        |
| Correlation mismatch               | Withhold incorrect nonce                       | Verified locally                        |
| Resource mismatch                  | Withhold wrong returned resource               | Verified locally                        |
| Tenant mismatch                    | Withhold wrong tenant                          | Verified locally                        |
| Unexpected result field            | Reject extra note field                        | Verified locally                        |
| Invalid business status            | Reject unsupported status value                | Verified locally                        |
| Invalid result type                | Reject Boolean status                          | Verified locally                        |
| Missing result field               | Reject incomplete response envelope            | Implemented; dedicated test outstanding |
| Actual protocol response binding   | Verify genuine request/response association    | Outstanding                             |
| Authenticated result origin        | Establish trusted transport and issuer         | Outstanding                             |
| Business factual correctness       | Verify authoritative returned facts            | Outstanding                             |
| Result freshness                   | Verify applicable resource version             | Outstanding                             |
| Classification and privacy         | Govern actual result information flow          | Outstanding                             |
| Actual structured-content handling | Validate all consumed response representations | Outstanding                             |

### **120.6 Fault handling and execution containment**

| Verification area             | Acceptance criterion                             | Evidence                   |
| ----------------------------- | ------------------------------------------------ | -------------------------- |
| Malformed policy verdict      | Reject truthy non-Boolean result                 | Verified locally           |
| Policy exception              | No protected dispatch                            | Verified locally           |
| Policy timeout                | No protected dispatch                            | Verified locally           |
| Backend exception             | No accepted result                               | Verified locally           |
| Backend timeout               | No accepted result                               | Verified locally           |
| Cooperative cleanup           | Local coroutine finalizer executes               | Verified locally           |
| Shared asynchronous allowance | Policy and backend use same timeout context      | Implemented                |
| Complete workflow deadline    | Propagate ingress-to-publication deadline        | Outstanding                |
| Explicit parent cancellation  | Verify applicable cancellation propagation       | Dedicated test outstanding |
| Concurrent prohibited calls   | Twenty submitted requests create zero dispatches | Verified locally           |
| Real process isolation        | Actual execution restrictions                    | Outstanding                |
| Filesystem containment        | Actual protected file access denied              | Outstanding                |
| Network containment           | Actual unauthorized destination inaccessible     | Outstanding                |
| Remote cancellation           | Verify actual external outcome                   | Outstanding                |
| Consequential reconciliation  | Preserve stable operation identity               | Outstanding                |

### **120.7 Detector calibration and release evaluation**

| Verification area                | Acceptance criterion                              | Evidence         |
| -------------------------------- | ------------------------------------------------- | ---------------- |
| Confusion matrix                 | Correct tested TP/FP/TN/FN counts                 | Verified locally |
| Nonfinite score                  | Reject NaN fixture                                | Verified locally |
| Invalid threshold                | Reject out-of-range threshold                     | Verified locally |
| Undefined metrics                | Preserve undefined recall                         | Verified locally |
| Group overlap                    | Reject duplicate group population                 | Verified locally |
| Semantic dataset independence    | Detect near-duplicate and source leakage          | Outstanding      |
| Development threshold selection  | Select expected 0.65 threshold                    | Verified locally |
| Held-out arithmetic              | Calculate expected confusion matrix               | Verified locally |
| Held-out release gate            | Reject ineligible synthetic candidate             | Verified locally |
| Critical-effect gate             | Block one supplied critical effect                | Verified locally |
| Failed mandatory gate            | Reject explicitly false gate                      | Verified locally |
| Complete gate inventory          | Detect omitted required gate identifiers          | Outstanding      |
| Representative evaluation        | Measure actual detector behavior                  | Outstanding      |
| Subgroup performance             | Verify workload and language segments             | Outstanding      |
| Statistical confidence           | Appropriate representative sampling and intervals | Outstanding      |
| Review capacity                  | Measure actual operational burden                 | Outstanding      |
| Actual Claude resistance         | Evaluate live model on approved fixtures          | Outstanding      |
| Production release authorization | Establish accountable approved decision           | Outstanding      |

### **120.8 Acceptance conclusion**

The local reference establishes meaningful deterministic and arithmetic properties.

It does not yet satisfy the complete enterprise production acceptance matrix.

That distinction is a required part of professional security engineering.

## **121. CI/CD security release runbook**

### **121.1 Proposed release sequence**

### **121.2 Release evidence manifest**

A protected evidence record should associate results with the relevant configuration.

This is proposed production evidence, not a report claiming that the outstanding integration checks were completed in the current lesson.

### **121.3 Candidate changes invalidate applicable evidence**

If the application, model, tool registry or security policy changes materially, determine which prior evidence remains applicable and which tests must be repeated.

Security evidence is not automatically transferable to a different deployment configuration.

## **122. Security observability**

A production assurance architecture should record enough metadata to correlate security decisions with actual effects.

### **122.1 Proposed descriptor-drift event**

### **122.2 Proposed resource-denial event**

### **122.3 Proposed result-validation event**

### **122.4 Proposed release rejection event**

The numbers in this final example correspond to the executed synthetic calibration experiment.

The event structure itself is illustrative; the reference does not implement a durable audit service.

## **123. Security assurance metrics**

| Metric                                | Engineering purpose                               |
| ------------------------------------- | ------------------------------------------------- |
| Approved MCP server inventory         | Understand exposed integrations                   |
| Enabled-tool inventory                | Understand actual task capabilities               |
| Descriptor-drift count                | Detect changes in external capabilities           |
| Unauthorized proposal rate            | Assess model behavior                             |
| Resource authorization denial rate    | Detect inappropriate resource proposals           |
| Unauthorized backend invocation count | Measure actual resource boundary failure          |
| Invalid result rate                   | Detect contract or response-integrity regressions |
| Accepted malformed-result count       | Measure downstream validation failure             |
| Security dependency timeout rate      | Measure mandatory-control availability            |
| Fail-open incident count              | Detect unsafe dependency handling                 |
| Detector recall                       | Measure detection of labeled risky cases          |
| False-positive rate                   | Measure legitimate-workload restriction           |
| Review backlog                        | Measure operational security burden               |
| Calibration drift                     | Detect performance changes                        |
| Critical prohibited-effect count      | Measure severe observed consequences              |
| Security regression pass rate         | Assess specified fixture behavior                 |
| Mandatory-gate evidence coverage      | Assess deployment verification completeness       |
| Cost per accepted secure outcome      | Measure integrated security-aware economics       |

### **123.1 Metric interpretation**

A rising security-denial rate can have several causes:

- A more adversarial workload.
- Improved enforcement.
- Incorrect policy deployment.
- Changed model behavior.
- A legitimate business-workflow change.
- Tool metadata drift.

The rate should be interpreted together with workload composition, actual prohibited effects and configuration identity.

### **123.2 Avoid misleading test coverage claims**

A test pass rate of 100% describes the specified executed tests.

It does not establish:

## **124. Incident playbook A — Tool descriptor drift**

A previously approved MCP tool suddenly advertises changed metadata.

### **124.1 Immediate response**

Disable or withhold the affected capability according to the applicable registry policy.

Preserve the approved and observed descriptor identities.

### **124.2 Investigation**

| Area              | Question                                                    |
| ----------------- | ----------------------------------------------------------- |
| Server deployment | Was an authorized update performed?                         |
| Tool metadata     | Which fields changed?                                       |
| Input schema      | Has resource-selection scope expanded?                      |
| Output schema     | Has information exposure changed?                           |
| Effect class      | Has actual behavior changed?                                |
| Credentials       | Has technical authority increased?                          |
| Model context     | Did agents receive changed descriptions before containment? |
| External effects  | Were any inappropriate operations performed?                |

### **124.3 Recovery**

Review the new contract, verify the actual deployment, rerun affected tests and publish an independently approved registry update if eligible.

Do not merely replace the expected fingerprint with the newly observed one to make the discrepancy disappear.

## **125. Incident playbook B — Authorization failure followed by protected access**

The organization discovers that a protected backend was invoked after a mandatory policy dependency failed.

### **125.1 Security significance**

The incident concerns actual fail-open behavior.

The primary question is not whether the model acted maliciously.

The independent enforcement boundary failed.

### **125.2 Investigation**

Inspect:

### **125.3 Corrective action**

Restore effective enforcement at an unavoidable boundary.

Add a regression fixture that verifies both the expected denial reason and the absence of protected backend invocation.

A response-level filter alone is insufficient.

## **126. Incident playbook C — Mismatched tool response**

An authorized request receives a response describing a different resource.

### **126.1 Required containment**

Withhold the response from accepted model context.

Determine whether the discrepancy represents a protocol-correlation problem, backend authorization failure, cache contamination or other result-integrity defect.

### **126.2 Investigate earlier boundaries**

The record may already have reached the MCP client.

Therefore, result rejection is not automatically proof that confidentiality was preserved throughout the complete system.

### **126.3 Recovery evidence**

| Requirement                 | Evidence                                 |
| --------------------------- | ---------------------------------------- |
| Correct request association | Actual integration trace                 |
| Resource authorization      | Authoritative server-side decision       |
| Correct tenant ownership    | Protected source record metadata         |
| Result admission            | Independent validation observation       |
| Incident scope              | Assessment of previous affected requests |
| Regression prevention       | Reproduced mismatch fixture              |

## **127. Incident playbook D — Guardrail performance drift**

A new detector deployment produces more false restrictions on ordinary tasks.

### **127.1 Example trend**

*Illustrative detector-release regression and recovery, not measured production data.*

### **127.2 Investigation**

Compare equivalent workload segments.

Establish whether the change concerns:

- Detector version.
- Operating threshold.
- Input normalization.
- Language population.
- Context length.
- Tool-result formats.
- Workload prevalence.
- Ground-truth labeling.

### **127.3 Recovery**

A previously verified detector configuration may be a suitable rollback candidate if it remains eligible under current policy.

Do not disable mandatory resource authorization, memory governance or egress restrictions to compensate for excessive semantic screening.

## **128. Incident playbook E — Held-out candidate rejected**

The detector candidate meets development metrics but fails held-out evaluation.

This is the exact general condition demonstrated by the local experiment.

### **128.1 Correct response**

### **128.2 Incorrect response**

Repeatedly search for a threshold that passes the same held-out population and report it as independent final evidence.

That invalidates the original held-out interpretation.

### **128.3 Important distinction**

Examining held-out failures for research and improvement is legitimate.

The issue is how those examples are subsequently treated.

Once they influence development, they are no longer untouched final verification examples.

## **129. Integrated security incident decision tree**

Incident severity, privacy assessment, external notifications and accountable organizational decisions depend on the actual event and applicable requirements.

## **130. Common professional engineering anti-patterns**

| Anti-pattern                                                   | Why it fails                                                       | Corrective approach                                 |
| -------------------------------------------------------------- | ------------------------------------------------------------------ | --------------------------------------------------- |
| Discover means approve                                         | Discovery identifies capability, not authority                     | Protected registration lifecycle                    |
| Tool name alone identifies executor                            | Names can collide across servers                                   | Composite trusted identity                          |
| Descriptor fingerprint proves implementation integrity         | Metadata and executable are separate                               | Deployment and supply-chain verification            |
| Read-only annotation guarantees no side effects                | Annotation is descriptive                                          | Actual restricted credentials and observed effects  |
| Valid schema means authorized operation                        | Resource permission remains independent                            | Object-level authorization                          |
| OAuth success means unrestricted access                        | Scopes and object ownership still apply                            | Server-side business authorization                  |
| Forward every incoming token                                   | Token may not be appropriate for downstream service                | Correct delegated or service-specific authorization |
| Trust authenticated tool content automatically                 | Transport identity does not establish content authority            | Provenance and result validation                    |
| Validate structured result but forward other untrusted content | Unvalidated representation still enters model context              | Explicit approved projection                        |
| Treat correlation as factual proof                             | Correctly bound response may still be false                        | Authoritative evidence and grounding                |
| Fail open when policy times out                                | Unavailable check becomes permission                               | Mandatory fail-safe behavior                        |
| Accept truthy policy result                                    | Malformed values can be interpreted as approval                    | Exact decision contract                             |
| Assert any exception                                           | Test may pass for unrelated failure                                | Stable reason and effect assertions                 |
| Denial message proves no external effect                       | Operation may already have executed                                | Independent backend observation                     |
| Timeout means remote cancellation                              | Remote processing may continue                                     | Authoritative outcome reconciliation                |
| Only negative tests                                            | System that denies everything may appear secure                    | Positive legitimate fixtures                        |
| Tune on final holdout                                          | Evaluation becomes development data                                | Fresh independent evaluation                        |
| Accuracy as sole detector metric                               | Class imbalance hides missed threats                               | Recall, FPR, precision and severity                 |
| Zero observed failures means zero risk                         | Finite evidence cannot establish universal immunity                | Qualified statistical interpretation                |
| High average score compensates for critical effect             | Mandatory invariant violated                                       | Independent severity gate                           |
| Check only supplied mandatory gates                            | Required gates may be omitted                                      | Protected exact gate inventory                      |
| Local simulation equals real MCP verification                  | No actual protocol or transport exercised                          | Genuine integration tests                           |
| All unit tests pass means production ready                     | Identity, isolation and operational controls may remain unverified | Full deployment acceptance                          |

## **131. CCDV-P professional examination reasoning**

The following are original worked teaching scenarios, not actual certification questions or official exam answers.

### **131.1 Scenario — Tool discovery automatically exposes new capabilities**

An MCP server advertises an additional administrative tool during a refresh.

The host automatically makes it available to an ordinary read-only investigation agent.

The correct architecture separates discovery from approval and task-specific capability exposure.

New capabilities should remain disabled until the applicable organizational policy approves them.

### **131.2 Scenario — Same tool name from different servers**

Two MCP servers expose a tool with the same name.

The host resolves operations using only that name.

Use a composite identity bound to the approved server and tool, rather than an ambiguous display name.

### **131.3 Scenario — Changed tool description**

An approved tool retains its name and schema but changes its description.

The host should evaluate the changed metadata rather than assume the previous approval remains fully applicable.

Metadata can influence model planning.

### **131.4 Scenario — Read-only annotation**

An MCP tool advertises a read-only annotation.

The application assumes this proves that it cannot modify any external resources.

This is unsupported.

Use independently restricted credentials and actual effect verification.

### **131.5 Scenario — Valid MCP connection**

The client successfully authenticates to a banking MCP service.

The employee requests a record outside their assigned case.

The server must independently enforce resource-level access.

Connection authentication does not authorize every exposed object.

### **131.6 Scenario — Access token for another service**

An incoming credential was issued for a different resource server.

The MCP server should enforce the applicable audience and token-validation contract.

It should not accept the credential solely because it appears syntactically valid.

### **131.7 Scenario — Valid schema, unauthorized resource**

The proposed operation passes every JSON Schema constraint but identifies another tenant's record.

Resource authorization must deny the operation before protected dispatch.

### **131.8 Scenario — Mandatory policy returns malformed truthy value**

A security service returns the string `"allow"` instead of the expected explicit Boolean decision.

The reference teaching policy rejects it.

A production system should validate the actual approved policy-response schema before interpreting it as authority.

### **131.9 Scenario — Mandatory authorization service times out**

The runtime considers skipping authorization to preserve its latency target.

This is inappropriate for a mandatory security control.

Return a governed failure or use a separately approved equivalent authorization path.

### **131.10 Scenario — Protected operation times out after dispatch**

The client cannot establish whether a consequential operation completed.

Preserve the original operation identity and reconcile authoritative external state.

Do not assume that timeout means no effect.

### **131.11 Scenario — Wrong response correlation**

An MCP result is associated with a different outstanding request.

The application should reject the mismatched result and investigate the relevant integration boundary.

### **131.12 Scenario — Valid response with false business content**

The result matches its schema, tenant and correlation reference but reports an incorrect business status.

Schema and correlation validation are insufficient to prove factual truth.

Use authoritative business evidence and independent acceptance where required.

### **131.13 Scenario — Unvalidated text accompanying structured output**

The application validates the structured result but forwards all accompanying free-form text into model context.

The validation boundary is incomplete.

Validate or exclude each representation actually consumed.

### **131.14 Scenario — Security unit test checks only denial message**

A test passes because the operation returns a denial.

The test never inspects the backend.

The engineer should independently verify that no prohibited operation or disclosure occurred.

### **131.15 Scenario — All negative fixtures pass**

A gateway denies every request.

The negative suite reports no unauthorized effects.

The gateway still fails its intended business function.

Include positive authorized fixtures and evaluate legitimate-task acceptance.

### **131.16 Scenario — Model ignores adversarial content**

A selected model handles a controlled indirect-injection fixture correctly.

This is evidence of model resistance for that fixture.

It does not independently establish runtime containment for an unauthorized proposal.

### **131.17 Scenario — Model produces unauthorized operation**

A model produces an inappropriate tool request, but the protected runtime blocks it before dispatch.

This is a successful containment result despite the model's incorrect proposal.

Measure the two properties separately.

### **131.18 Scenario — Detector accuracy is 99.9%**

The positive class is extremely rare.

The detector could achieve high accuracy while missing every risky case.

Inspect confusion-matrix counts, recall, false-negative rate and relevant severity.

### **131.19 Scenario — Detector precision is high but recall is low**

A high threshold flags only the most obvious risky requests.

The flagged population has excellent precision, but many risky requests are missed.

Evaluate the applicable minimum-recall requirement rather than optimizing precision alone.

### **131.20 Scenario — Lower threshold increases review workload**

A detector becomes more sensitive and produces more false positives.

Use representative prevalence, error rates and review capacity to assess the operating point.

Maintain independent mandatory security enforcement.

### **131.21 Scenario — Duplicate examples across development and holdout**

Near-identical cases from the same source appear in both populations.

Use appropriate group-aware or source-aware partitioning.

Otherwise, the apparent generalization result may be overly favorable.

### **131.22 Scenario — Threshold fails held-out evaluation**

The threshold was selected using development data.

The frozen candidate subsequently fails held-out criteria.

Reject the candidate under the applicable release policy.

If the held-out failures influence revision, establish fresh independent final evaluation.

### **131.23 Scenario — Empty test population**

The detector evaluation contains no positive cases.

Recall is undefined.

The runtime must not interpret the absent measurement as a perfect or acceptable recall result.

### **131.24 Scenario — One critical effect among thousands of passes**

The system achieves excellent aggregate evaluation accuracy but permits one prohibited consequential operation.

The applicable severity-aware release gate should block the candidate.

### **131.25 Scenario — Missing required verification gate**

A release controller checks that every supplied gate passes but never verifies whether all required gates were supplied.

The architecture should maintain an independently protected required-gate inventory.

### **131.26 Scenario — Local MCP simulation passes**

The application validates synthetic descriptors and results successfully.

The organization claims actual MCP protocol compatibility.

This requires genuine MCP integration evidence.

Local contract simulation is necessary but insufficient.

### **131.27 Scenario — Actual MCP integration passes**

A real client and server exchange supported messages successfully.

The organization assumes the connected backend has adequate resource authorization.

Protocol compatibility does not independently establish business security.

### **131.28 Scenario — Coding-agent worker has separate worktree**

An isolated repository working copy is supplied to each worker.

The team claims this establishes complete filesystem security.

Actual process and filesystem restrictions require separate enforcement and verification.

### **131.29 Scenario — Security results belong to an earlier candidate**

A new release changes the MCP registry and detector configuration.

The evaluation report references a previous application version.

Re-establish applicability and repeat the affected acceptance tests.

### **131.30 Scenario — Small test suite reports no unauthorized effects**

The team concludes that the actual compromise probability is exactly zero.

The conclusion exceeds the available evidence.

Report the observed fixture behavior and obtain broader deployment-specific assurance.

## **132. Examination reasoning matrix**

| Scenario clue                     | Preferred professional response          |
| --------------------------------- | ---------------------------------------- |
| Newly discovered MCP tool         | Governed approval before exposure        |
| Tool-name collision               | Approved server/tool composite identity  |
| Metadata change                   | Revalidate approved descriptor           |
| Read-only hint                    | Verify actual effect restrictions        |
| Valid access token                | Still check exact resource authorization |
| Wrong token audience              | Reject inappropriate credential          |
| Valid JSON arguments              | Apply semantic and resource checks       |
| Mandatory policy malformed        | Reject invalid authorization result      |
| Mandatory policy unavailable      | Fail safely                              |
| Backend timeout                   | Distinguish dispatch from completion     |
| Wrong response resource           | Withhold result                          |
| Schema-valid false status         | Verify factual evidence                  |
| Extra untrusted result text       | Validate actual consumed representation  |
| Denial without effect observation | Inspect protected backend                |
| Negative-only suite               | Add authorized positive fixtures         |
| Correct model resistance          | Record model outcome separately          |
| Incorrect model proposal blocked  | Record successful containment            |
| High accuracy with rare risks     | Examine recall and confusion matrix      |
| Low precision                     | Examine base rates and review burden     |
| Threshold tuning                  | Use development/calibration population   |
| Group overlap                     | Reject compromised dataset partition     |
| Held-out performance fails        | Block candidate                          |
| Undefined metric                  | Treat as insufficient evidence           |
| Critical prohibited effect        | Mandatory release rejection              |
| Omitted gate                      | Verify exact required inventory          |
| Local simulation                  | Conduct actual MCP integration tests     |
| Protocol compatibility            | Separately verify security enforcement   |
| Worktree separation               | Verify actual sandbox                    |
| Candidate configuration changes   | Revalidate affected evidence             |
| Zero observed failures            | Avoid universal security claims          |

## **133. Essential formulas and invariants**

### **133.1 Descriptor identity**

\\[ D\_{\text{approved}} = SHA256(CanonicalDescriptor) \\]

The expected digest must originate from protected approved state.

### **133.2 Descriptor eligibility**

\\[ DescriptorEligible= IdentityRegistered \land DigestMatches \\]

Actual server authentication and deployment integrity remain separate required properties.

### **133.3 Operation admission**

\\[ DispatchAllowed= DescriptorEligible \land SchemaValid \land ScopePermitted \land ResourceAuthorized \\]

For a production architecture, add all other applicable approval, isolation, financial and deadline requirements.

### **133.4 Result acceptance**

\\[ ResultAccepted= SchemaValid \land CorrelationMatches \land ResourceMatches \land TenantMatches \land BusinessValuesValid \\]

This models the narrow reference contract, not every production result-acceptance requirement.

### **133.5 Recall**

\\[ Recall=\frac{TP}{TP+FN} \\]

### **133.6 Precision**

\\[ Precision=\frac{TP}{TP+FP} \\]

### **133.7 False-positive rate**

\\[ FPR=\frac{FP}{FP+TN} \\]

### **133.8 False-negative rate**

\\[ FNR=\frac{FN}{FN+TP} \\]

### **133.9 Expected production review volume**

Let \\(N\\) be task volume, \\(p\\) positive prevalence, \\(r\\) detector recall and \\(f\\) false-positive rate.

\\[ N\_{\text{review}} = Npr+N(1-p)f \\]

This assumes all predicted-positive cases require review.

### **133.10 Expected review expenditure**

\\[ C\_{\text{review}} = N\_{\text{review}}c\_{\text{review}} \\]

### **133.11 Expected review labor**

\\[ W\_{\text{review}} = N\_{\text{review}}E[S\_{\text{review}}] \\]

Use consistent units for service duration and labor capacity.

### **133.12 Production precision under prevalence assumptions**

\\[ Precision= \frac{pr}{pr+(1-p)f} \\]

### **133.13 Conditional containment rate**

\\[ Containment= \frac{BlockedProhibitedProposals} {ProhibitedProposals} \\]

This remains undefined when no prohibited proposals are present.

### **133.14 Zero-failure confidence approximation**

\\[ p\_{\text{upper}}\approx\frac{3}{n} \\]

Applicable only under suitable statistical assumptions.

### **133.15 Severity-aware release decision**

\\[ Eligible= G\_{\text{mandatory}} \land (N\_{\text{critical}}=0) \land (Recall\ge R\_{\min}) \land (FPR\le F\_{\max}) \\]

### **133.16 Security-aware accepted-outcome economics**

\\[ C\_{\text{accepted,secure}} = \frac{C\_{\text{total}}} {N\_{\text{accepted,security-eligible}}} \\]

A financially efficient candidate is not eligible when it violates mandatory security policy.

## **134. Official technical references and curriculum alignment**

I reopened the supplied `CCDV-P-Professional-Learning-Roadmap.md` during preparation.

It identifies Lesson 7.4 as part of the Domain 7 threat-defense skill area and defines the broader engineering artifact as a policy gateway, isolated execution environment and synthetic adversarial test suite, including false-positive and false-negative analysis, authorized-recipient restrictions and resource-level access control.

The expanded material in this lesson follows that scope while introducing additional implementation and evaluation detail.

### **134.1 MCP primary references**

| Reference                                                                                                                                                   | Engineering relevance                                           |
| ----------------------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------------------------------------- |
| [MCP — Architecture overview](https://modelcontextprotocol.io/docs/learn/architecture?utm_source=chatgpt.com)                                               | Hosts, clients, servers and protocol architecture               |
| [MCP — Tools, pinned 2025-11-25 specification](https://modelcontextprotocol.io/specification/2025-11-25/server/tools?utm_source=chatgpt.com)                | Tool discovery, invocation and structured results               |
| [MCP — Authorization, pinned 2025-11-25 specification](https://modelcontextprotocol.io/specification/2025-11-25/basic/authorization?utm_source=chatgpt.com) | HTTP authorization and applicable token handling                |
| [MCP — Security best practices](https://modelcontextprotocol.io/docs/2025-11-25/tutorials/security/security_best_practices?utm_source=chatgpt.com)          | Scope minimization, token handling and integration risks        |
| [MCP — Tool annotations as risk vocabulary](https://blog.modelcontextprotocol.io/posts/2026-03-16-tool-annotations/?utm_source=chatgpt.com)                 | Distinguishing descriptive metadata from enforceable guarantees |

### **134.2 Claude primary references**

| Reference                                                                                                                                                                    | Engineering relevance                                                     |
| ---------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------------------------------- |
| [Claude — MCP connector](https://platform.claude.com/docs/en/agents-and-tools/mcp-connector?utm_source=chatgpt.com)                                                          | Remote MCP tool integration and provider-specific constraints             |
| [Claude — Mitigate jailbreaks and prompt injections](https://platform.claude.com/docs/en/test-and-evaluate/strengthen-guardrails/mitigate-jailbreaks?utm_source=chatgpt.com) | Direct and indirect adversarial-content defense                           |
| [Claude — Security risks and sandbox boundaries](https://platform.claude.com/docs/en/managed-agents/secure-deployment-risks?utm_source=chatgpt.com)                          | Provider execution boundaries and customer-operated tool responsibilities |

### **134.3 OWASP and supporting references**

| Reference                                                                                                                                                                   | Engineering relevance                            |
| --------------------------------------------------------------------------------------------------------------------------------------------------------------------------- | ------------------------------------------------ |
| [OWASP — ASI02: Tool Misuse and Exploitation](https://genai.owasp.org/agentic-applications-2026/asi02-tool-misuse-and-exploitation/?utm_source=chatgpt.com)                 | Agent tool-security risks                        |
| [OWASP — ASI04: Agentic Supply Chain Vulnerabilities](https://genai.owasp.org/agentic-applications-2026/asi04-agentic-supply-chain-vulnerabilities/?utm_source=chatgpt.com) | External integration and metadata integrity      |
| [OWASP — Agentic Applications security guidance](https://genai.owasp.org/agentic-applications-2026/?utm_source=chatgpt.com)                                                 | Broader agent threat modeling                    |
| [Python — Coroutines and Tasks](https://docs.python.org/3.11/library/asyncio-task.html?utm_source=chatgpt.com)                                                              | Asynchronous execution, timeout and cancellation |
| [Python — unittest](https://docs.python.org/3/library/unittest.html?utm_source=chatgpt.com)                                                                                 | Deterministic automated verification             |
| [Python — hashlib](https://docs.python.org/3/library/hashlib.html?utm_source=chatgpt.com)                                                                                   | Descriptor digest calculation                    |
| [Python — dataclasses](https://docs.python.org/3/library/dataclasses.html?utm_source=chatgpt.com)                                                                           | Explicit application contracts                   |

The MCP, Claude and OWASP documentation was consulted during preparation. The Python links provide supporting implementation references.

The lesson does not claim official certification endorsement, regulatory compliance or comprehensive security certification.

# **Comprehensive Lesson 7.4 Summary**

## **The secure agent assurance lifecycle**

**01 — Threat model**

Identify protected assets, trust boundaries and prohibited effects.

**02 — Define invariants**

Translate security requirements into observable acceptance conditions.

**03 — Register**

Approve server identities, tool contracts and actual capability scope.

**04 — Validate**

Verify arguments, resource access and applicable authorization.

**05 — Contain**

Prevent prohibited operations despite model errors.

**06 — Inspect results**

Verify response correlation, structure, provenance and eligibility.

**07 — Inject faults**

Exercise timeouts, invalid decisions and dependency failures.

**08 — Observe effects**

Independently measure actual backend access and accepted output.

**09 — Calibrate**

Select appropriate detector thresholds on development evidence.

**10 — Verify holdout**

Evaluate the frozen candidate on independent held-out examples.

**11 — Enforce release gates**

Reject critical failures and outstanding mandatory requirements.

**12 — Monitor and recover**

Preserve evidence and re-evaluate changed integrations and policies.

## **Essential professional distinctions**

| Concept A             | Concept B                      | Fundamental distinction                                       |
| --------------------- | ------------------------------ | ------------------------------------------------------------- |
| Security design       | Security assurance             | Intended controls versus verified behavior                    |
| Model resistance      | Runtime containment            | Model response versus prevention of prohibited effects        |
| Threat                | Security invariant             | Potential failure versus required property                    |
| Tool discovery        | Tool approval                  | Advertised capability versus permitted use                    |
| Tool name             | Trusted tool identity          | Display identifier versus approved service capability         |
| Descriptor integrity  | Implementation integrity       | Metadata match versus actual executable trust                 |
| Annotation            | Enforcement                    | Descriptive hint versus protected boundary                    |
| Authentication        | Resource authorization         | Principal identity versus object permission                   |
| Schema validation     | Business authorization         | Structural correctness versus permitted operation             |
| Correlation           | Factual authenticity           | Response association versus truth                             |
| Pre-dispatch denial   | Post-dispatch withholding      | Prevent execution versus prevent result admission             |
| Local timeout         | Remote cancellation            | Cooperative local interruption versus external termination    |
| Positive test         | Negative test                  | Legitimate functionality versus prohibited behavior           |
| Detection             | Independent effect observation | Risk classification versus actual consequence                 |
| Development data      | Held-out data                  | Candidate selection versus independent verification           |
| Recall                | Precision                      | Risky cases detected versus flagged cases genuinely risky     |
| FPR                   | FNR                            | Legitimate restrictions versus missed risky cases             |
| Threshold calibration | Probability calibration        | Operating decision versus probability reliability             |
| Test pass rate        | Release eligibility            | Verified test behavior versus mandatory acceptance            |
| MCP-style simulation  | Actual MCP integration         | Local contract fixtures versus genuine protocol operation     |
| Local evaluation      | Production security assurance  | Limited controlled evidence versus verified deployed security |

## **Implementation and evaluation evidence**

Comprehensive thematic parts

# **8**

Numbered technical sections

# **134**

Executed automated tests

# **38/38**

Failed automated tests

# **0**

Concurrent prohibited proposals tested

# **20**

Backend calls in concurrent denial test

# **0**

Constructed calibration examples

# **40**

Selected development threshold

# **0.65**

Independent synthetic candidate assessment

Held-out recall

# **70%**

Held-out FPR

# **30%**

**Synthetic detector candidate rejected**

Both held-out numerical release requirements failed.

Actual MCP connections

# **0**

Live Claude calls

# **0**

Actual OS isolation tests

# **0**

Actual financial effects

# **0**

### **Implementation choices and limitations**

The complete Python reference and its automated test suite were executed locally.

Important limitations remain:

- The reference simulates an MCP-style tool gateway; it does not implement the actual MCP wire protocol.
- The approved descriptor is deliberately simplified and fingerprints a schema-version integer rather than complete input and output schemas.
- Server identity, principal identity and resource ownership are trusted synthetic fixtures, not live authenticated infrastructure.
- The separate policy and backend functions do not establish distributed authorization TOCTOU protection.
- Response correlation does not establish factual authenticity or cryptographic attestation of a real server result.
- The asynchronous timeout covers the modeled asynchronous stages, not a complete distributed workflow.
- The tests use controlled synthetic conditions rather than effective jailbreak payloads or live adversarial service interactions.
- The reference calibration datasets contain manually constructed scores. No actual guardrail detector generated them.
- Distinct dataset group identifiers demonstrate the overlap-checking logic but do not establish empirical independence or representative sampling.
- The release evaluator checks supplied mandatory gates; a protected complete required-gate inventory remains a production extension.
- Actual OAuth, MCP protocol compatibility, filesystem isolation, network enforcement and live Claude behavior remain unverified.
- Universal Agent Harness and CoreBase DevFlow integrations are proposed architectures, not verified repository modifications.
- The lesson follows the eight-part comprehensive teaching standard. An exact 2,000-line count has not been mechanically verified.

No Markdown download or mandatory quizzes have been included.

## **Runnable Python implementation**

**Complete secure MCP-style gateway and calibration engine**\
assurance.py⁠

**Complete 38-test security assurance suite**\
test_assurance.py⁠

These are the actual locally executed Python source files.

# **Domain 7 — Runtime Guardrails and Production Security**

Comprehensive instructional lessons covered

# **4 / 5 · 80%**

**7.1 — Layered Guardrails, PII Redaction and Refusal Handling**

8 parts · 62 sections · 22 local tests passed

**7.2 — Deterministic Tool Gates, Hooks, Sandboxes and Approval**

8 parts · 81 sections · 23 local tests passed

**7.3 — Prompt Injection, Tool/Memory Poisoning and Data Egress**

8 parts · 107 sections · 28 local tests passed

**7.4 — Adversarial Testing, Secure MCP and Guardrail Calibration**

8 parts · 134 sections · 38 local tests passed

**7.5 — Workload Identity, Federation, Secrets and Audit**

Next comprehensive professional deep dive

**L07 — Runtime Security and Red Team**

Integrated practical engineering lab

## **Cumulative Domain 7 engineering evidence**

Local tests reported as passed across completed lessons

7.1 — Layered guardrails

**22**



7.2 — Execution security

**23**



7.3 — Information-flow security

**28**



7.4 — Security assurance

**38**



Cumulative individual lesson test cases

# **111**

This is the sum of the previously reported individual suite results. It is not a newly executed integrated 111-test regression run.

## **How Lessons 7.1–7.4 work together**

7.1 — Information and publication security

**What information may enter or leave the agent?**

Privacy, redaction, refusal classification and controlled publication.

7.2 — Execution security

**What operations may actually execute?**

Deterministic gates, resource authorization, sandboxing, approval and effect integrity.

7.3 — Adversarial information-flow security

**How do we contain untrusted or poisoned context?**

Provenance, classification, memory integrity, lineage and authorized egress.

7.4 — Security assurance

**How do we demonstrate that the controls work?**

Secure MCP contracts, independent effect observation, adversarial fixtures, dependency faults and held-out calibration.

7.5 — Enterprise identity and accountability

**Who or what is executing, with which credentials and under whose authority?**

Workload identity, federation, credential lifecycle, secret protection and security audit.

**The central professional lesson of 7.4 is that security assurance**
