---
status: learning
tags: [ai-engineering, anthropic, ccdv-p]
updated: 2026-12
---

# **Lesson 7.5 — Workload Identity, Federation, Secrets and Audit**

**CCDV-P · Domain 7 — Runtime Guardrails and Production Security**

**Comprehensive professional engineering deep dive**

Lesson 7.5 completes the instructional portion of Domain 7.

Throughout Lessons 7.1–7.4, we established controls for protecting information, authorizing tool execution, containing prompt injection, securing MCP integrations and evaluating security effectiveness.

All those controls depend on a fundamental assumption:

**The runtime knows who or what is performing an operation, which authority it possesses, and whether that authority remains valid.**

Without trustworthy identity, even a correctly implemented authorization policy can make the wrong decision.

Without credential isolation, a restricted agent may inherit capabilities it should never possess.

Without reliable audit evidence, an organization may be unable to establish which worker executed a consequential operation, on whose behalf, and under which policy.

Lesson 7.5 brings these concerns together into an enterprise identity, credential and accountability architecture.

## **Lesson overview**

| Attribute                | Description                                            |
| ------------------------ | ------------------------------------------------------ |
| Lesson                   | 7.5 — Workload Identity, Federation, Secrets and Audit |
| Domain                   | Runtime Guardrails and Production Security             |
| Engineering level        | Professional / Senior AI Engineer                      |
| Primary competency       | Enterprise identity and credential security            |
| Practical environment    | Python 3.11+                                           |
| Suggested study duration | 6–8 hours                                              |
| Prerequisites            | Lessons 7.1–7.4                                        |
| Next milestone           | L07 — Runtime Security and Red Team                    |

## **Eight-part lesson structure**

| Part | Professional engineering focus                                          |
| ---- | ----------------------------------------------------------------------- |
| I    | Identity first principles, threat modeling and trusted authority        |
| II   | OAuth 2.0, OpenID Connect, federation and workload identity             |
| III  | Credential lifecycle, delegation and confused-deputy prevention         |
| IV   | Secret management, credential isolation and protected execution         |
| V    | Privacy-preserving audit, integrity and operational assurance           |
| VI   | Complete runnable Python implementation and executed verification       |
| VII  | Enterprise banking, Universal Agent Harness and CoreBase DevFlow        |
| VIII | Production acceptance, ADR, incident response and examination reasoning |

## **Evidence boundaries**

This lesson maintains the same distinction between architectural proposals and actual verification established in the preceding lessons.

| Evidence category                     | Meaning                                                                     |
| ------------------------------------- | --------------------------------------------------------------------------- |
| Local identity simulation             | Synthetic principals, credentials, authority and resource records           |
| Cryptographic integrity demonstration | Actual local cryptographic operations over teaching data                    |
| Real federated identity               | An actual identity provider authenticates a human or workload               |
| Actual token validation               | Verification against a genuine trusted issuer and token-validation contract |
| Production secret management          | A deployed vault or protected credential broker                             |
| Production audit assurance            | Durable, independently protected and attributable evidence                  |
| Live Claude behavior                  | Observed behavior through an actual authorized Claude integration           |

The practical implementation will use synthetic credentials and banking records.

No actual banking credentials, customer information or production identity infrastructure are required.

No Markdown download or mandatory quizzes are included.

# **Part I — Identity First Principles, Threat Modeling and Trusted Authority**

## **1. Learning objectives**

By the end of this lesson, you should be able to design an enterprise agent runtime in which identity, authorization and credentials are independently controlled throughout the execution lifecycle.

| Competency                  | Professional capability                                                         |
| --------------------------- | ------------------------------------------------------------------------------- |
| Human identity              | Establish the accountable human principal                                       |
| Workload identity           | Identify the actual executing service or agent                                  |
| Authentication              | Establish trustworthy identity                                                  |
| Authorization               | Evaluate permitted operations and resources                                     |
| Federation                  | Establish governed trust between identity domains                               |
| Delegation                  | Represent authority exercised on another principal's behalf                     |
| Short-lived credentials     | Limit credential lifetime and exposure                                          |
| Token validation            | Verify issuer, audience, subject, expiry and applicable scopes                  |
| Confused-deputy prevention  | Prevent privileged services from exercising authority for unauthorized requests |
| Credential isolation        | Separate workers, tenants and destination-specific authority                    |
| Secret management           | Govern storage, injection, rotation and revocation                              |
| Audit integrity             | Detect applicable alterations to security evidence                              |
| Privacy-aware observability | Preserve accountability without unnecessarily exposing protected information    |
| Failure handling            | Prevent unavailable identity services from creating permission                  |
| Enterprise assurance        | Verify actual security boundaries independently                                 |

## **2. Identity is the foundation of security policy**

Consider the deterministic resource-authorization rule introduced in Lesson 7.2.

```
allowed = (    principal.tenant == resource.tenant    and principal.subject == resource.owner    and "refund.read" in principal.permissions)
```

This rule looks reasonable.

However, it assumes that `principal` represents a trustworthy identity.

If an untrusted model or user can construct that object with arbitrary values, the authorization rule becomes ineffective.

### **2.1 Trusted context construction**

The runtime must establish the principal independently of model-generated content.

**Untrusted request**

Task description and proposed arguments

**Trusted authentication**

Verified principal and session

**Trusted execution context**

Authenticated identity · Authorized scope · Tenant · Purpose · Execution reference

**Deterministic authorization boundary**

Evaluate actual resource and operation eligibility

The request may specify the intended task.

It cannot independently establish the identity or privileges used to execute that task.

## **3. Authentication, authorization and accountability**

These three concepts answer different questions.

| Concept        | Question                                                                          |
| -------------- | --------------------------------------------------------------------------------- |
| Authentication | Who or what is this principal?                                                    |
| Authorization  | What is that principal permitted to do?                                           |
| Accountability | Can the actual operation be attributed to the appropriate identity and authority? |

### **3.1 Authentication example**

An employee signs into an approved banking application.

The application's trusted identity integration establishes that the employee is Alice.

### **3.2 Authorization example**

Alice has permission to investigate a particular refund but not to issue the refund independently.

Authentication establishes Alice's identity.

Authorization establishes the limits of her permitted actions.

### **3.3 Accountability example**

An audit event records that a particular investigation worker performed an authorized read on Alice's behalf.

The event must distinguish the human who initiated the task from the workload that executed it.

### **3.4 Core invariant**

\\[ Authenticated\not\Rightarrow Authorized \\]

A successful login does not establish unlimited resource access.

## **4. Human identity versus workload identity**

An agent system involves more than one identity.

A human may initiate a task, but a service, worker or agent runtime may execute it.

### **4.1 Identity categories**

| Identity                 | Example              | Responsibility                                |
| ------------------------ | -------------------- | --------------------------------------------- |
| Human principal          | Banking employee     | Initiates an authorized objective             |
| Application identity     | Banking assistant    | Operates the approved application             |
| Workload identity        | Investigation worker | Performs assigned execution                   |
| Service identity         | Refund API           | Protects authoritative business resources     |
| Reviewer identity        | Financial approver   | Authorizes applicable consequential operation |
| Agent execution identity | Particular agent run | Correlates specific workflow activity         |

### **4.2 Why these identities must remain separate**

Suppose a banking employee requests an investigation.

The application delegates work to an investigation agent.

The agent uses an approved banking service.

If the system records only the application identity, it may lose the identity of the initiating employee.

If it records only the employee identity, it may lose the identity of the workload that actually executed the operation.

A secure system preserves both when they are relevant.

### **4.3 Actor versus subject**

A useful delegation model distinguishes:

- **Subject:** The principal on whose behalf the operation is performed.
- **Actor:** The actual principal or workload exercising delegated authority.

For example:

```
subject: employee-alice

actor: investigation-worker-17

tenant: retail

purpose: assigned-refund-investigation

execution_ref: synthetic-run-101
```

These are illustrative application fields.

They do not establish a standard token format or prove the underlying identity.

## **5. Identity chains in multi-agent systems**

A supervisor may delegate work to several specialized workers.

Each worker needs an independently identifiable execution context.

**Authenticated employee**

Initiating human subject

**Trusted agent supervisor**

Validates task scope and delegates bounded authority

Reader

Scoped reads

Verifier

Evidence checks

Executor

Approved effects

Each workload has its own identity, allowed capabilities, credential profile and execution scope. The initiating subject remains attributable where applicable.

### **5.1 Delegation is not unrestricted impersonation**

A delegated worker should receive only the authority needed for its assigned task.

It should not automatically acquire every privilege belonging to the initiating employee or supervising application.

### **5.2 Identity continuity**

When one worker delegates to another, the application should preserve relevant attribution and independently establish the receiving worker's permitted authority.

A text handoff claiming that a worker possesses a particular role is not sufficient.

This connects directly to the provenance controls in Lesson 7.3.

## **6. The confused-deputy problem**

The confused-deputy problem occurs when a privileged component exercises its authority on behalf of a request that is not independently authorized to cause that operation.

### **6.1 Banking example**

An investigation assistant possesses a service credential capable of reading multiple records.

An employee requests a record outside their assigned case.

If the assistant uses its own broader credential without checking the employee's authority, the assistant becomes an inappropriate intermediary.

The protected service's technical ability to return the record does not make the employee's request authorized.

### **6.2 Secure authorization conjunction**

A useful application-level rule is:

\\[ EffectiveAuthority = HumanAuthority \cap WorkloadAuthority \cap TaskAuthority \cap ResourcePolicy \\]

This is a conceptual intersection of applicable authority sets.

The exact production policy may additionally include approval, jurisdiction, time, recipient and processing-purpose restrictions.

### **6.3 Example**

| Authority source     | Allowed capabilities        |
| -------------------- | --------------------------- |
| Employee             | Read refund, propose refund |
| Investigation worker | Read refund                 |
| Current task         | Read refund                 |
| Resource policy      | Read assigned refund only   |

The effective authority is limited to reading the assigned refund.

Neither the employee's broader permission nor the service's technical ability expands the worker's current task scope.

## **7. Interactive effective-authority simulator**

Illustrative delegated banking operation

Human principal possesses operation authority

Workload possesses operation authority

Operation belongs to current delegated task

Exact resource access is authorized

Applicable credential is valid

Initiating principal authorized

Executing workload authorized

Operation within delegated task

Exact resource accessible

Applicable credential currently valid

# **Eligible under modeled authority**

All mandatory conditions must pass. Broader workload privileges do not compensate for missing human or resource authority.

Try removing human authority while retaining a valid workload credential.

The operation remains denied.

This is the central confused-deputy prevention property.

## **8. Identity and credential threat model**

The runtime must account for failures affecting both identity establishment and credential use.

| Threat category                 | Protected property             | Defensive control                          |
| ------------------------------- | ------------------------------ | ------------------------------------------ |
| Forged identity claims          | Principal authenticity         | Trusted authentication                     |
| Incorrect token audience        | Service-specific authority     | Audience validation                        |
| Expired credentials             | Temporal validity              | Expiration enforcement                     |
| Excessive scopes                | Least privilege                | Scoped credential issuance                 |
| Unauthorized delegation         | Effective authority            | Protected delegation policy                |
| Cross-tenant credential use     | Tenant isolation               | Credential and resource binding            |
| Secret exposure                 | Confidentiality                | Vault and execution isolation              |
| Revoked identity remains active | Current authorization          | Revocation and policy freshness            |
| Incorrect secret rotation       | Credential lifecycle integrity | Versioned rotation procedure               |
| Audit alteration                | Evidence integrity             | Protected audit storage and authentication |
| Missing audit evidence          | Accountability                 | Mandatory audit admission                  |
| Identity service failure        | Safe execution                 | Fail-closed protected access               |

### **8.1 Model-generated identity claims**

An agent might generate:

```
{
  "principal": "administrator",
  "permission": "refund.execute"
}
```

The application must not interpret this as authenticated authority.

It is merely generated content.

### **8.2 Tool-result identity claims**

A returned document might claim that a user has administrator privileges.

That claim must be checked against the appropriate authoritative identity or authorization service.

The document does not become an identity provider.

### **8.3 Historical identity claims**

An earlier memory entry may describe a worker as privileged.

The runtime must evaluate current authority.

Historical memory is not a suitable replacement for current credential and authorization validation.

# **Part II — OAuth 2.0, OpenID Connect, Federation and Workload Identity**

## **9. Identity federation first principles**

Identity federation allows one security domain to rely on identity assertions established by another trusted domain.

For example, an enterprise may operate a central identity provider while its banking applications, engineering systems and cloud workloads operate in separate environments.

Rather than maintaining unrelated passwords and permanent credentials for every service, the organization can establish governed trust relationships.

### **9.1 Traditional identity architecture**

```
Application A → Separate credentials
Application B → Separate credentials
Application C → Separate credentials
Application D → Separate credentials
```

This increases the number of credentials that need to be provisioned, protected and revoked.

### **9.2 Federated identity architecture**

**Trusted enterprise identity provider**

Authentication · Identity assertions · Credential lifecycle

Banking

Local authorization

Agent runtime

Local authorization

Engineering

Local authorization

Federation establishes a governed identity relationship. Each participating resource service still evaluates its own applicable authorization policy.

### **9.3 Federation does not mean universal trust**

Trust relationships must be explicitly configured.

A security domain must determine:

- Which identity issuers are trusted.
- Which subjects are eligible.
- Which credentials are accepted.
- Which audiences are appropriate.
- Which claims influence authorization.
- Which identities require additional verification.
- Which resource restrictions remain locally enforced.

Accepting an identity from another domain does not require accepting all of that domain's privileges.

## **10. OAuth 2.0 versus OpenID Connect**

These technologies are closely related, but they address different primary responsibilities.

### **10.1 OAuth 2.0**

OAuth 2.0 provides a framework for obtaining and using delegated authorization to access protected resources.

The client obtains an access token under an applicable grant and presents it to the relevant resource server.

### **10.2 OpenID Connect**

OpenID Connect adds an interoperable identity layer to OAuth 2.0.

It allows a client to establish information about an authenticated end user using the applicable authentication flow and ID token.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://openid.net\&sz=32)

openid.net



### **10.3 Comparison**

| Property               | OAuth 2.0                          | OpenID Connect                              |
| ---------------------- | ---------------------------------- | ------------------------------------------- |
| Primary responsibility | Delegated resource access          | User authentication                         |
| Typical token          | Access token                       | ID token, alongside applicable OAuth tokens |
| Intended consumer      | Protected resource server          | Relying-party client                        |
| Core question          | Is this resource access permitted? | Who authenticated?                          |
| API authorization      | Primary concern                    | Not the purpose of the ID token itself      |

### **10.4 Professional rule**

Do not substitute an ID token for an access token merely because both may use JWT serialization.

A valid ID token intended for a client application is not automatically a valid API credential.

## **11. OAuth participants**

| Participant          | Responsibility                                                 |
| -------------------- | -------------------------------------------------------------- |
| Resource owner       | Principal associated with protected resources or authorization |
| Client               | Application requesting authorized resource access              |
| Authorization server | Issues applicable credentials under its policy                 |
| Resource server      | Hosts protected APIs and validates applicable access authority |

In a banking-agent workflow:

```
Employee:
    Initiating human.

Agent host:
    Client application.

Enterprise authorization infrastructure:
    Authorization server.

Refund service:
    Resource server.
```

The model itself is not automatically any of these trusted protocol participants.

The application may use model-generated proposals while retaining control over actual credential issuance and use.

## **12. Human authentication using authorization code flow**

For an interactive human-facing application, a common architecture uses the authorization code flow with appropriate protections such as PKCE.

RFC 9700 provides current OAuth security best practices, including authorization-code protections, audience restriction and consideration of sender-constrained access tokens.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://datatracker.ietf.org\&sz=32)

IETF Datatracker



### **12.1 Conceptual sequence**

Protected APIIdentity providerAgent applicationEmployeeProtected APIIdentity providerAgent applicationEmployee#chatgpt-mermaid-\_r_43v\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_43v\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_43v\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_43v\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_43v\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_43v\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_43v\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_43v\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_43v\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_43v\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_43v\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_43v\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_43v\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_43v\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_43v\_ p{margin:0;}#chatgpt-mermaid-\_r_43v\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_43v\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_43v\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_43v\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_43v\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_43v\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_43v\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_43v\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_43v\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_43v\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_43v\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_43v\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_43v\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_43v\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_43v\_ .labelText,#chatgpt-mermaid-\_r_43v\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_43v\_ .loopText,#chatgpt-mermaid-\_r_43v\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_43v\_ .sectionTitle,#chatgpt-mermaid-\_r_43v\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_43v\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_43v\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_43v\_ .noteText,#chatgpt-mermaid-\_r_43v\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_43v\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_43v\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_43v\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_43v\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_43v\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_43v\_ .actor-man circle,#chatgpt-mermaid-\_r_43v\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_43v\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_43v\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_43v\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_43v\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_43v\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_43v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_43v\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_43v\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_43v\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_43v\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_43v\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_43v\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_43v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_43v\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_43v\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_43v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_43v\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_43v\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_43v\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Begin sign-inAuthorization requestAuthenticate and evaluate authorizationAuthorization codeProtected code exchange with PKCEApplicable tokensValidate identity and establish sessionAccess token for approved APIValidate credential and resource accessAuthorized result

### **12.2 What PKCE does**

Proof Key for Code Exchange binds the authorization-code exchange to information established by the initiating client.

It helps prevent interception of an authorization code from being sufficient to complete an unauthorized token exchange.

It is not a substitute for every other authentication and application-security requirement.

### **12.3 Other required controls**

An actual application must implement applicable:

- Redirect URI restrictions.
- Authorization-response correlation.
- Session protection.
- Token validation.
- CSRF protections.
- OIDC nonce handling where applicable.
- Secure credential storage.
- Current resource authorization.

The local implementation later in this lesson does not implement a browser login flow.

## **13. Workload authentication**

A background worker generally cannot perform an interactive human login for every operation.

Workload authentication establishes the identity of the software performing the task.

### **13.1 Typical approaches**

| Approach                       | Identity foundation                            |
| ------------------------------ | ---------------------------------------------- |
| Managed cloud identity         | Trusted cloud workload environment             |
| Federated workload credentials | Assertions from an approved external issuer    |
| OAuth client credentials       | Authentication of a confidential client        |
| Mutual TLS                     | Certificate and private-key possession         |
| SPIFFE-based identity          | Governed workload identity documents           |
| Signed workload assertions     | Approved issuer and cryptographic verification |

Each approach has a distinct threat model.

### **13.2 Client credentials are not user delegation**

An OAuth client-credentials grant can establish authority associated with a client acting on its own behalf.

It does not automatically establish that a particular human authorized the operation.

If an agent operates on behalf of a human, preserve and enforce the applicable delegation relationship separately.

### **13.3 Avoid shared fleet credentials**

Suppose 100 agent workers share one permanent administrator credential.

A compromise of one worker could affect every resource reachable through that credential.

The organization would also struggle to attribute actions to individual workloads.

Prefer independently identifiable workloads with bounded credentials and appropriate resource permissions.

## **14. Workload identity using SPIFFE concepts**

SPIFFE provides a framework for identifying workloads across computing environments.

Its concepts include workload identities, trust domains, verifiable identity documents and mechanisms for obtaining identity material.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://spiffe.io\&sz=32)

SPIFFE



### **14.1 Illustrative identities**

```
spiffe://bank.example/agent/refund-reader

spiffe://bank.example/agent/refund-executor

spiffe://bank.example/service/refund-api
```

These are fictional teaching identities.

### **14.2 Trust domain**

A trust domain establishes an identity namespace associated with applicable trust infrastructure.

Two workloads sharing a trust domain are not automatically authorized to perform every operation against each other.

### **14.3 Identity document**

An identity document provides evidence of the workload's identity according to the applicable trust configuration.

Examples include X.509-SVIDs and JWT-SVIDs.

An authenticated service connection still requires application authorization.

### **14.4 SPIFFE versus SPIRE**

SPIFFE describes standards and identity concepts.

SPIRE provides an implementation that supports establishment and delivery of SPIFFE identities.

A production design may use these technologies or another appropriately governed workload-identity mechanism.

The local Python lab does not deploy either.

## **15. Service-to-service authentication and mutual TLS**

Mutual TLS can establish authenticated identities on both sides of a protected connection when appropriate certificates and trust policies are used.

### **15.1 Conceptual architecture**

**Agent worker**

Workload identity A

mTLS

**Refund API**

Service identity B

**Independent business authorization**

Subject · Actor · Tenant · Resource · Operation · Purpose

### **15.2 Authentication is still not permission**

A successful mutually authenticated connection establishes applicable endpoint identity.

The refund service must still determine whether the connected workload can execute the particular requested operation.

### **15.3 Sender-constrained credentials**

OAuth deployments can additionally use mechanisms that bind a token's use to possession of applicable key material, such as mTLS-bound access tokens or DPoP.

These mechanisms reduce some credential-replay risks but do not replace resource authorization.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.rfc-editor.org\&sz=32)

RFC Editor



## **16. Credential types and their responsibilities**

| Credential           | Intended responsibility                                                   |
| -------------------- | ------------------------------------------------------------------------- |
| ID token             | Communicate applicable authentication information to a relying party      |
| Access token         | Authorize access to a protected resource under its contract               |
| Refresh token        | Obtain replacement access tokens under authorization-server policy        |
| Workload certificate | Authenticate a workload within an applicable trust relationship           |
| API key              | Authenticate or identify a caller according to service-specific semantics |
| Session cookie       | Maintain an authenticated application session                             |
| Approval reference   | Represent separately governed consequential-operation consent             |

These objects must not be treated as interchangeable.

### **16.1 Authentication token versus approval**

An employee's valid access token does not necessarily establish that the employee approved a particular financial mutation.

Lesson 7.2's exact-operation approval remains an independent requirement.

### **16.2 Credential versus identity reference**

A workload identifier may be visible in logs and protected metadata.

A bearer token is authorization material and ordinarily requires stronger confidentiality controls.

An opaque identifier that functions as a bearer credential must be protected accordingly.

## **17. JWT and opaque access tokens**

An OAuth access token does not have to be a JWT.

### **17.1 JWT access token**

A JWT can carry claims whose authenticity and applicability are validated according to the selected token profile.

RFC 9068 defines a specific JWT profile for OAuth 2.0 access tokens.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.rfc-editor.org\&sz=32)

RFC Editor



### **17.2 Opaque access token**

An opaque token generally acts as a reference to authorization state maintained by trusted infrastructure.

A resource server may validate it through an appropriate token-introspection service or another approved authoritative mechanism.

### **17.3 Comparison**

| Property                   | JWT access token                                       | Opaque access token                        |
| -------------------------- | ------------------------------------------------------ | ------------------------------------------ |
| Claims visible to consumer | Usually yes for signed, unencrypted JWTs               | Not necessarily                            |
| Validation                 | Cryptographic and claims validation                    | Authoritative lookup or introspection      |
| Revocation behavior        | Depends on expiry and additional revocation mechanisms | Depends on authoritative state and caching |
| Offline validation         | Possible under appropriate profile                     | Usually not inherently available           |
| Privacy                    | Claims may be readable without a verification key      | Can minimize exposed claims                |
| Application complexity     | Key distribution and claim validation                  | Introspection availability and consistency |

Neither representation is universally superior.

Select according to the applicable architecture, revocation requirements and threat model.

### **17.4 Teaching implementation choice**

The runnable lab will use opaque random handles referencing an in-memory trusted credential registry.

It will not generate or verify real OAuth JWTs.

Actual HMAC operations will be used separately for the audit-integrity demonstration.

This keeps the identity simulation distinct from production cryptographic token validation.

## **18. Token-validation requirements**

A resource service must validate the credential according to the applicable issuer and token profile.

### **18.1 Validation dimensions**

| Dimension                                   | Required security question                                          |
| ------------------------------------------- | ------------------------------------------------------------------- |
| Token type                                  | Is this the correct kind of credential?                             |
| Cryptographic authenticity or introspection | Does trusted infrastructure establish validity?                     |
| Issuer                                      | Is the issuing authority trusted?                                   |
| Audience                                    | Is the token intended for this resource service?                    |
| Subject                                     | Which applicable principal does it represent?                       |
| Actor                                       | Which workload is exercising delegated authority, where applicable? |
| Scope                                       | Which operations are eligible?                                      |
| Expiration                                  | Is the token still valid?                                           |
| Not-before                                  | Has the token's validity period begun, where applicable?            |
| Revocation                                  | Is current use still permitted?                                     |
| Tenant                                      | Does the trusted identity mapping authorize this tenant?            |

Not every token profile uses identical claims.

The production validator must follow the specific credential and issuer contract.

### **18.2 Decoding is not verification**

Reading the claims of a JWT does not independently authenticate them.

Application logic must not use unverified token claims as trusted principal information.

### **18.3 JWT validation boundaries**

Production JWT validation should use an established library configured for the expected token profile.

Among other requirements, the service must establish appropriate trusted verification keys and permitted algorithms.

It must not select trust settings solely from untrusted token content.

### **18.4 Tenant claim qualification**

Tenant-specific claims are often application or identity-provider extensions.

Their meaning must be explicitly mapped to authoritative organizational tenant and resource policy.

The presence of a field named `tenant` does not itself establish tenant authority.

## **19. Audience restriction**

A credential issued for one service should not automatically be valid at another service.

### **19.1 Example**

```
credential:
  issuer: enterprise-authentication
  audience: refund-api
  scope: refund.read
```

The credential may be appropriate for the refund service.

It should not automatically authorize access to a deployment service or secret-management API.

### **19.2 Resource-specific credentials**

**Credential intended for Refund API**

**Refund API**

Matching audience

**Deployment API**

Incorrect audience

A valid token for the wrong audience remains ineligible.

### **19.3 Connection to MCP**

The MCP resource service must validate credentials intended for its applicable authorization boundary.

An incoming access token must not be passed indiscriminately to unrelated downstream APIs.

This extends the secure MCP design introduced in Lesson 7.4.

## **20. Federated trust and local authorization**

A federated identity relationship should establish an authenticated principal without automatically importing every external authorization claim.

### **20.1 Proposed mapping**

```
trusted_issuer: engineering-identity-provider

external_subject: workload-123

local_identity:
  actor: verification-worker
  tenant: engineering

local_authority:
  - repository.read
  - verification.execute
```

The local policy determines the applicable permitted authority.

### **20.2 Why explicit mapping matters**

Different identity providers may use similar group or role names with different meanings.

For example, a role called `administrator` in a test system should not automatically establish administrative authority in production.

### **20.3 Trust-domain separation**

Production, staging and development identities should have explicit boundaries.

Federation should not silently collapse those boundaries merely because the systems use compatible identity protocols.

# **Part III — Credential Lifecycle, Delegation and Confused-Deputy Prevention**

## **21. Short-lived credentials**

A credential should ordinarily remain valid only for the period needed to perform its authorized function.

Long-lived credentials increase the potential consequences of unintended disclosure, inappropriate reuse and delayed revocation.

### **21.1 Credential lifetime comparison**

| Credential lifetime | Potential benefit        | Potential disadvantage                 |
| ------------------- | ------------------------ | -------------------------------------- |
| Several minutes     | Limits exposure duration | More frequent renewal                  |
| Several hours       | Fewer issuance requests  | Longer exposure window                 |
| Several days        | Operational convenience  | Increased revocation dependence        |
| Indefinite          | Minimal renewal overhead | Significant persistent credential risk |

These are conceptual trade-offs. The appropriate lifetime depends on the credential type, workload, issuer capabilities and threat model.

### **21.2 Example workload credential**

```
credential_policy:

  workload: refund-investigation-worker

  audience: refund-api

  permitted_scopes:
    - refund.read

  maximum_lifetime_seconds: 300

  renewable: through-trusted-broker-only
```

The model cannot extend the lifetime by changing a generated timestamp.

### **21.3 Workflow lifetime versus credential lifetime**

An agent workflow may run for two hours while using credentials that expire every five minutes.

The workflow does not require a two-hour bearer token.

Instead, an appropriately authenticated workload can obtain renewed authority through a trusted broker, subject to current task and identity policy.

## **22. Credential issuance economics**

Shorter credential lifetimes can reduce the period of credential validity, but they increase the frequency of credential renewal.

This creates a connection with Domain 6's fleet economics and capacity-planning concepts.

### **22.1 Simplified issuance model**

Let:

- \\(W\\) be the number of continuously active workers.
- \\(T\\) be the credential lifetime in seconds.
- \\(r\\) be the fraction of the lifetime elapsed before renewal.

Then the approximate steady-state credential issuance rate is:

\\[ \lambda\_{\text{issue}} = \frac{W}{rT} \\]

This assumes each worker independently obtains one credential and renews at a regular interval.

### **22.2 Worked example**

Assume:

```
Active workers: 10,000

Credential lifetime: 300 seconds

Renewal point: 80% of lifetime
```

The renewal interval is:

\\[ 300(0.8)=240\text{ seconds} \\]

The approximate issuance rate is:

\\[ \frac{10000}{240} = 41.67\text{ requests/second} \\]

If the lifetime is reduced to 60 seconds while retaining the same renewal fraction:

\\[ \frac{10000}{48} = 208.33\text{ requests/second} \\]

The issuer must support approximately five times the steady-state issuance workload.

### **22.3 Renewal synchronization**

If all 10,000 workers begin at the same time and renew at the same interval, the actual load can be much more bursty than the steady-state average suggests.

Appropriate renewal scheduling and randomized timing can reduce synchronized load.

The runtime must still ensure that renewal happens within the credential's applicable validity period.

## **23. Interactive credential lifetime and capacity simulator**

Illustrative steady-state credential renewal model

Active workers

**10,000**



Credential lifetime

**300s**



Renewal point

**80% of lifetime**



Issuer capacity

**100 requests/s**



Renewal interval

# **240s**

Average issuance demand

# **41.67/s**

Daily steady-state issuance

# **3,600,000**

Modeled issuer utilization

# **41.7%**

Modeled remaining capacity: 58.33 requests/s.This is an average-rate model. It excludes synchronized renewal bursts, retries, startup load, queueing and issuer failures.

The appropriate response to an overloaded identity service is to improve capacity, renewal scheduling or the approved credential architecture.

It is not automatically appropriate to remove credential expiration.

## **24. Delegated authority**

Delegation allows one principal to exercise appropriately bounded authority on behalf of another.

OAuth token exchange, defined in RFC 8693, provides a standardized framework through which applicable security tokens can be exchanged, including delegation and impersonation use cases.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://www.rfc-editor.org\&sz=32)

RFC Editor



### **24.1 Conceptual delegated operation**

An employee is authorized to read an assigned refund.

The agent runtime delegates the investigation to a read-only worker.

The worker obtains a credential limited to:

```
subject: employee-alice

actor: refund-reader

audience: refund-api

scope:
  - refund.read

task: investigation-demo

lifetime: bounded
```

The example represents the desired application semantics rather than an exact RFC token serialization.

### **24.2 Delegation versus impersonation**

| Property       | Delegation                              | Impersonation                                         |
| -------------- | --------------------------------------- | ----------------------------------------------------- |
| Human subject  | Preserved where applicable              | Represented by the acting principal's credential      |
| Actual actor   | Separately identifiable                 | May not be apparent to the downstream consumer        |
| Authority      | Explicitly bounded by delegation policy | Depends on the impersonation arrangement              |
| Accountability | Can preserve both subject and actor     | Requires careful preservation of external attribution |

For enterprise agent systems, preserving both the initiating subject and actual workload identity is generally useful for authorization, incident investigation and audit.

### **24.3 Delegation must be explicitly authorized**

A worker cannot grant itself delegated authority merely because a supervisor's handoff text describes it as authorized.

The trusted identity or authorization infrastructure must establish the grant.

## **25. Scope attenuation**

Scope attenuation means reducing authority as it passes through a delegation boundary.

A delegated worker should not receive more authority than the applicable upstream grant permits.

### **25.1 Authority intersection**

Suppose the organization maintains three authority sets:

\\[ H=\\{\text{read},\text{propose},\text{approve}\\} \\]

\\[ W=\\{\text{read},\text{propose}\\} \\]

\\[ T=\\{\text{read}\\} \\]

Where:

- \\(H\\) represents human authority.
- \\(W\\) represents workload authority.
- \\(T\\) represents task authority.

Then:

\\[ H\cap W\cap T=\\{\text{read}\\} \\]

The eligible delegated scope is read-only.

### **25.2 Requested scope**

A newly requested grant \\(G\\) should satisfy:

\\[ G\subseteq H\cap W\cap T \\]

Otherwise, the request exceeds the eligible delegated authority.

### **25.3 Reference implementation choice**

The local identity engine calculates the intersection of the trusted synthetic human, worker and task permission sets.

It rejects issuance when the requested scope is not a subset of that intersection.

It also checks the current intersection again before using the grant.

This demonstrates scope attenuation and current-authority enforcement within the modeled runtime.

## **26. Delegation must have task scope**

A worker may possess a general capability to perform a certain operation but still be assigned to a narrower objective.

### **26.1 Example**

```
worker_authority:

  - refund.read

  - policy.read

current_task_authority:

  - refund.read
```

Even though the worker generally has the `policy.read` capability, a specific task may not require or permit it.

### **26.2 Execution binding**

A grant can be associated with a particular execution or task identity.

The reference implementation binds each credential to:

```
Tenant.

Human subject.

Workload actor.

Audience.

Granted scopes.

Run identity.

Issuance time.

Expiration time.
```

It checks the trusted actor, tenant and run supplied by the simulated invocation boundary before the protected read.

### **26.3 Important production qualification**

Run binding is an application-specific restriction.

An ordinary OAuth token does not necessarily contain an agent-run identifier.

A production runtime may enforce this restriction through a trusted grant registry, session binding or another appropriate authorization mechanism.

## **27. Confused-deputy prevention through independent authority**

Return to the banking assistant example.

The refund service may possess credentials that technically permit access to a substantial record population.

The agent application must not simply use those credentials for every requested resource.

### **27.1 Insecure authority flow**

\#chatgpt-mermaid-\_r_455\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_455\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_455\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_455\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_455\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_455\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_455\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_455\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_455\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_455\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_455\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_455\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_455\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_455\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_455\_ p{margin:0;}#chatgpt-mermaid-\_r_455\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_455\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_455\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_455\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_455\_ .label text,#chatgpt-mermaid-\_r_455\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_455\_ .node rect,#chatgpt-mermaid-\_r_455\_ .node circle,#chatgpt-mermaid-\_r_455\_ .node ellipse,#chatgpt-mermaid-\_r_455\_ .node polygon,#chatgpt-mermaid-\_r_455\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_455\_ .rough-node .label text,#chatgpt-mermaid-\_r_455\_ .node .label text,#chatgpt-mermaid-\_r_455\_ .image-shape .label,#chatgpt-mermaid-\_r_455\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_455\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_455\_ .rough-node .label,#chatgpt-mermaid-\_r_455\_ .node .label,#chatgpt-mermaid-\_r_455\_ .image-shape .label,#chatgpt-mermaid-\_r_455\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_455\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_455\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_455\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_455\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_455\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_455\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_455\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_455\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_455\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_455\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_455\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_455\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_455\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_455\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_455\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_455\_ .icon-shape,#chatgpt-mermaid-\_r_455\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_455\_ .icon-shape p,#chatgpt-mermaid-\_r_455\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_455\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_455\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_455\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_455\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_455\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_455\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_455\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_455\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_455\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_455\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_455\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_455\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_455\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_455\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_455\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_455\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_455\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_455\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_455\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_455\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_455\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_455\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_455\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_455\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_455\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_455\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_455\_ .node rect,#chatgpt-mermaid-\_r_455\_ .node circle,#chatgpt-mermaid-\_r_455\_ .node ellipse,#chatgpt-mermaid-\_r_455\_ .node polygon,#chatgpt-mermaid-\_r_455\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_455\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_455\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_455\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_455\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_455\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Employee requestAgent proposalBroad service credentialProtected record

This architecture relies on the agent interpreting employee authority correctly without an independent resource boundary.

### **27.2 Governed authority flow**

\#chatgpt-mermaid-\_r_456\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_456\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_456\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_456\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_456\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_456\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_456\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_456\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_456\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_456\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_456\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_456\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_456\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_456\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_456\_ p{margin:0;}#chatgpt-mermaid-\_r_456\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_456\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_456\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_456\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_456\_ .label text,#chatgpt-mermaid-\_r_456\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_456\_ .node rect,#chatgpt-mermaid-\_r_456\_ .node circle,#chatgpt-mermaid-\_r_456\_ .node ellipse,#chatgpt-mermaid-\_r_456\_ .node polygon,#chatgpt-mermaid-\_r_456\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_456\_ .rough-node .label text,#chatgpt-mermaid-\_r_456\_ .node .label text,#chatgpt-mermaid-\_r_456\_ .image-shape .label,#chatgpt-mermaid-\_r_456\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_456\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_456\_ .rough-node .label,#chatgpt-mermaid-\_r_456\_ .node .label,#chatgpt-mermaid-\_r_456\_ .image-shape .label,#chatgpt-mermaid-\_r_456\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_456\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_456\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_456\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_456\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_456\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_456\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_456\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_456\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_456\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_456\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_456\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_456\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_456\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_456\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_456\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_456\_ .icon-shape,#chatgpt-mermaid-\_r_456\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_456\_ .icon-shape p,#chatgpt-mermaid-\_r_456\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_456\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_456\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_456\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_456\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_456\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_456\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_456\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_456\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_456\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_456\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_456\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_456\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_456\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_456\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_456\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_456\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_456\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_456\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_456\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_456\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_456\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_456\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_456\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_456\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_456\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_456\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_456\_ .node rect,#chatgpt-mermaid-\_r_456\_ .node circle,#chatgpt-mermaid-\_r_456\_ .node ellipse,#chatgpt-mermaid-\_r_456\_ .node polygon,#chatgpt-mermaid-\_r_456\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_456\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_456\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_456\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_456\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_456\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Authenticated employeeTrusted delegated taskAuthenticated workloadScoped credential brokerCurrent authorizationExact resource eligible?Withhold dispatchRestricted executorAuthorized resultNoYes

### **27.3 Professional distinction**

The workload credential authenticates or authorizes the workload according to its contract.

The resource policy separately determines whether the workload may perform the requested operation on behalf of the applicable subject.

## **28. Current authorization and stale grants**

A credential may remain within its expiration period even though the underlying permission has changed.

### **28.1 Example timeline**

A current-policy check can restrict continued use after a role is withdrawn, even before the original credential expires.

### **28.2 Revocation approaches**

| Approach             | Security implication                                          |
| -------------------- | ------------------------------------------------------------- |
| Expiry only          | Credential may remain usable until its validity ends          |
| Online introspection | Can evaluate current authoritative token state                |
| Revocation list      | Rejects credentials known to be revoked                       |
| Policy reevaluation  | Detects changed underlying operation permissions              |
| Session termination  | Restricts continuing use within the affected session boundary |
| Credential rotation  | Replaces underlying authentication material                   |

These approaches can complement one another.

Actual revocation behavior depends on propagation delays, caches and the enforcement points involved.

### **28.3 Local reference behavior**

The engine checks both explicit grant revocation and the current permission intersection.

If the human, workload or task permission is withdrawn, the previously issued credential no longer permits the protected read.

The test suite verifies each of those three cases separately.

## **29. Expiration boundaries**

Expiration should have explicit semantics.

The reference uses:

\\[ t\_{\text{issued}}\le t\_{\text{now}}\<t\_{\text{expires}} \\]

### **29.1 Worked example**

A grant is issued at synthetic time 100 with a lifetime of 60 seconds.

\\[ t\_{\text{expires}}=160 \\]

| Current time | Eligible under the time condition? |
| ------------ | ---------------------------------- |
| 99           | No                                 |
| 100          | Yes                                |
| 130          | Yes                                |
| 159          | Yes                                |
| 160          | No                                 |
| 161          | No                                 |

### **29.2 Clock differences**

Distributed systems may encounter clock skew between issuers and resource services.

The applicable token profile and organizational policy should define appropriate bounded clock tolerance.

An arbitrarily large tolerance can undermine the intended expiration restriction.

### **29.3 Wall clock versus monotonic clock**

Use the appropriate clock for the property being enforced.

| Property                           | Typical clock requirement                    |
| ---------------------------------- | -------------------------------------------- |
| Token issuance and absolute expiry | Trusted synchronized wall clock              |
| Local elapsed execution deadline   | Monotonic clock                              |
| Distributed audit timestamps       | Trusted wall clock with correlation metadata |
| Local latency measurements         | Monotonic high-resolution clock              |

The reference uses an injected wall-clock function for modeled credential validity and audit timestamps.

It does not implement production clock synchronization.

## **30. Interactive credential validation simulator**

Modeled credential checks — no real token or signature validation

Credential lifetime

**60s**



Time since issuance

**30s**



Issuer is trusted

Audience matches the intended resource service

Actor matches trusted workload identity

Tenant matches trusted execution context

Current operation scope remains authorized

Credential explicitly revoked

Remaining validity

# **30s**

Failed validation conditions

# **0**

# **Eligible modeled credential**

An unexpired credential can still be ineligible because of revocation, audience mismatch or withdrawn authority.

# **Part IV — Secret Management, Credential Isolation and Protected Execution**

## **31. Identity and secrets are different architectural concerns**

Identity establishes which principal is involved.

A secret is protected material that may enable authentication, authorization, cryptographic operations or access to another system.

Examples include:

| Secret category        | Typical responsibility                          |
| ---------------------- | ----------------------------------------------- |
| API key                | Access to a service under its specific contract |
| OAuth bearer token     | Authorized resource access                      |
| Refresh token          | Credential renewal                              |
| Database password      | Database authentication                         |
| Private signing key    | Cryptographic authentication                    |
| HMAC key               | Message authentication                          |
| Encryption key         | Confidentiality protection                      |
| Webhook signing secret | Verification of applicable webhook authenticity |

A model does not generally need to receive these secrets to reason about an operation.

It needs the approved tool contract and the minimum necessary task information.

## **32. Secret lifecycle management**

Secret management extends from creation through eventual retirement.

**01 — Create**Generate or obtain approved credential material.

**02 — Store**Protect the secret in an authorized management boundary.

**03 — Bind**Associate it with the intended workload, tenant, service and purpose.

**04 — Use**Resolve it through the protected execution boundary.

**05 — Monitor**Record appropriate access and lifecycle metadata.

**06 — Rotate**Introduce replacement credential material under a controlled policy.

**07 — Revoke**Terminate inappropriate or obsolete access.

**08 — Retire**Remove remaining obsolete material under the retention and deletion policy.

OWASP's secrets-management guidance emphasizes lifecycle controls, restricted access, centralized management, rotation and protected audit evidence.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://cheatsheetseries.owasp.org\&sz=32)

OWASP Cheat Sheet Series



### **32.1 Why a secret manager is useful**

A secret manager can centralize important responsibilities:

- Access policy.
- Credential storage.
- Version management.
- Rotation.
- Access auditing.
- Revocation coordination.

However, installing a secret manager does not independently establish that every agent worker receives only appropriate credentials.

The application still needs workload-specific and resource-specific controls.

## **33. Secret storage versus ordinary application memory**

Do not use ordinary agent memory as a credential store.

### **33.1 Why persistent memory is unsuitable**

Agent memory is often designed to be retrieved, summarized, compacted and supplied to later executions.

These characteristics create unnecessary exposure for bearer credentials and private keys.

### **33.2 Recommended separation**

| Information category            | Appropriate owner                          |
| ------------------------------- | ------------------------------------------ |
| User workflow preferences       | Governed agent memory                      |
| Investigation observations      | Scoped artifact or memory service          |
| Approved operating instructions | Protected policy repository                |
| Credential references           | Trusted execution configuration            |
| Actual credential material      | Protected secret-management infrastructure |
| Cryptographic keys              | Appropriate key-management system          |
| Credential-use evidence         | Protected audit service                    |

The distinction complements Lesson 7.3's memory-write governance.

### **33.3 Secret reference versus secret value**

An application can represent a required credential through an opaque reference.

```
credential_profile: refund-api-reader

credential_reference: managed-secret-reference
```

The model does not receive the underlying secret.

A trusted executor resolves the applicable reference only after satisfying authorization requirements.

## **34. Credential injection patterns**

Several architectural patterns can provide credentials to an executing service.

| Pattern                         | Characteristics                                                                               |
| ------------------------------- | --------------------------------------------------------------------------------------------- |
| Environment variables           | Convenient but may expose credentials to process code and descendants                         |
| Restricted mounted file         | Supports controlled file permissions but still requires actual filesystem isolation           |
| Secret-manager retrieval        | Obtains credential at execution time through an authorized service                            |
| Credential broker               | Establishes scoped credential access for the applicable workload                              |
| Egress injection                | Applies credential material at a trusted outbound-request boundary                            |
| Application-owned tool executor | Keeps the credential inside protected application code rather than model-accessible execution |

### **34.1 Environment variables are not automatically secure**

A secret stored in an environment variable may be available to:

- Application code.
- Child processes.
- Debugging infrastructure.
- Crash diagnostics.
- Untrusted scripts executed within the same environment.

Whether these exposures are possible depends on actual operating-system and runtime controls.

Do not assume that environment-variable storage alone establishes credential isolation.

### **34.2 Preferred boundary for privileged agent tools**

Where practical, keep long-lived or highly privileged credential material outside the agent's general-purpose code-execution environment.

Expose a narrowly governed operation instead.

## **35. Protected credential broker architecture**

**Agent worker**

Tool contract · Authorized task · No raw downstream secret

**Deterministic operation gateway**

Identity · Scope · Exact resource · Approval · Purpose

**Protected credential broker**

Resolve credential using trusted workload and destination identity

**Secret manager**

Protected credential material

**Approved service**

Actual server-side authorization

The model proposes an operation. Trusted infrastructure determines whether that operation may use the protected credential.

### **35.1 Credential resolution order**

A secure executor should establish:

```
Authenticated subject.

Authenticated workload.

Current delegated authority.

Registered operation.

Authorized resource.

Approved destination.

Applicable credential profile.

Required audit admission.
```

Only then should the protected executor use the credential.

### **35.2 Avoid arbitrary secret selection**

A model-generated request should not ordinarily select any secret name from a global vault.

The trusted runtime should resolve the appropriate credential using an independently approved mapping.

## **36. Credential isolation across tenants and workers**

A secret-management architecture must prevent an agent assigned to one tenant from inadvertently using another tenant's credential.

### **36.1 Proposed isolation key**

The local reference uses:

\\[ CredentialKey= (Tenant,Actor,Audience) \\]

For example:

```
retail / refund-reader / refund-api
```

is distinct from:

```
corporate / refund-reader / refund-api
```

### **36.2 Why actor identity matters**

Two workers may belong to the same tenant but have different capabilities.

The reader's credential should not automatically be interchangeable with a financial executor's credential.

### **36.3 Additional production dimensions**

An enterprise credential mapping may also include:

- Environment.
- Repository.
- Service deployment.
- Credential type.
- Operation.
- Processing purpose.
- Region.
- Session or workflow.

The appropriate combination depends on the organization's security policy.

### **36.4 Reference limitation**

The Python vault is an ordinary in-memory dictionary.

It demonstrates exact key lookup and independent metadata checks.

It does not establish actual process isolation, encryption at rest or protected secret storage.

## **37. Least privilege across agent roles**

Different responsibilities require different technical authority.

### **37.1 Enterprise banking roles**

| Worker                | Typical required access              | Unnecessary access          |
| --------------------- | ------------------------------------ | --------------------------- |
| Investigation reader  | Assigned records and approved policy | Financial mutation          |
| Evidence verifier     | Approved investigation evidence      | Credential administration   |
| Refund proposer       | Prepare structured candidate         | Direct payment execution    |
| Financial executor    | Exact approved transaction interface | Arbitrary record export     |
| Reconciliation worker | Authorized operation-state lookup    | Unrestricted new payments   |
| Publication worker    | Approved artifact and recipient      | Payment-service credentials |

### **37.2 Coding-agent roles**

| Worker                | Typical required access                                      |
| --------------------- | ------------------------------------------------------------ |
| Planner               | Assigned specifications and approved documentation           |
| Implementation worker | Assigned worktree and selected dependencies                  |
| Verification worker   | Restricted test and build environment                        |
| Reviewer              | Proposed change and independent evidence                     |
| Integration worker    | Approved integration status and scoped repository operations |
| Release worker        | Narrow protected release interface                           |

These are proposed role profiles, not verified identities or permissions in an existing deployment.

### **37.3 Separation of privileges**

An agent responsible for producing a change should not automatically possess the authority to approve and deploy that change.

The protected release service should establish current authorization and verify the exact approved artifact.

## **38. Secret rotation**

Rotation replaces credential material under a governed lifecycle.

### **38.1 Conceptual rotation sequence**

Agent workerProtected serviceCredential brokerSecret managerAgent workerProtected serviceCredential brokerSecret manager#chatgpt-mermaid-\_r_45o\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_45o\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_45o\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_45o\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_45o\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_45o\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_45o\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_45o\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_45o\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_45o\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_45o\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_45o\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_45o\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_45o\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_45o\_ p{margin:0;}#chatgpt-mermaid-\_r_45o\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_45o\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_45o\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_45o\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_45o\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_45o\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_45o\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_45o\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_45o\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_45o\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_45o\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_45o\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_45o\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_45o\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_45o\_ .labelText,#chatgpt-mermaid-\_r_45o\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_45o\_ .loopText,#chatgpt-mermaid-\_r_45o\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_45o\_ .sectionTitle,#chatgpt-mermaid-\_r_45o\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_45o\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_45o\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_45o\_ .noteText,#chatgpt-mermaid-\_r_45o\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_45o\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_45o\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_45o\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_45o\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_45o\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_45o\_ .actor-man circle,#chatgpt-mermaid-\_r_45o\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_45o\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_45o\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_45o\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_45o\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_45o\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_45o\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_45o\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_45o\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_45o\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_45o\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_45o\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_45o\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_45o\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_45o\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_45o\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_45o\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_45o\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_45o\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_45o\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Establish replacement credentialPublish eligible replacement versionRequest authorized operationUse current approved credentialAuthorized resultRetire old credential when appropriateMinimized result

The exact order and overlap policy depend on the service's supported credential lifecycle.

### **38.2 Rotation versus revocation**

| Operation  | Purpose                                                   |
| ---------- | --------------------------------------------------------- |
| Rotation   | Replace current credential material                       |
| Revocation | Remove authorization to use specified credential material |
| Expiration | End validity at the applicable temporal boundary          |
| Deletion   | Remove stored material according to policy                |

These are related but distinct.

Replacing a secret in a vault does not necessarily revoke the old credential at the external service.

### **38.3 Reference implementation**

The local engine increments the stored credential version and replaces its synthetic value.

Subsequent simulated backend reads record the new version.

The implementation does not communicate with an actual credential issuer or invalidate any real external secret.

## **39. Rotation overlap and availability**

An external service may support both the previous and replacement credentials during a controlled transition.

### **39.1 Conceptual timeline**

Illustrative controlled rotation overlap. The old credential must be appropriately revoked or retired at the actual protected service.

### **39.2 Emergency rotation**

If a credential is suspected to be compromised, an ordinary availability-oriented rotation overlap may be inappropriate.

The incident-response process should evaluate whether the old credential requires immediate revocation.

### **39.3 Key version tracking**

Applications and audit records can identify which credential version was used without exposing the actual credential.

For example:

```
credential_reference: refund-reader-profile

credential_version: 12
```

The version number supports operational diagnosis.

It is not bearer authorization material.

## **40. Claude-specific credential handling**

Provider-specific credential mechanisms must be distinguished from the general architecture.

### **40.1 Claude Managed Agents vaults**

The Claude documentation consulted for this lesson describes per-session vault references for third-party authentication.

This permits reusable agent definitions to remain separate from user-specific credentials.

The documentation currently labels Managed Agents vaults as beta and identifies the feature as not eligible for zero data retention or HIPAA. Those deployment limitations matter for regulated or confidential workloads.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



### **40.2 Self-hosted Managed Agents**

Anthropic's self-hosted agent identity documentation describes mechanisms for short-lived agent identity tokens, customer-managed secret storage and credential handling at an egress gateway.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://platform.claude.com\&sz=32)

Claude Platform Docs



These are provider-specific capabilities, not automatic properties of every Claude integration.

### **40.3 Integration architecture comparison**

| Claude integration           | Recommended credential boundary                                    |
| ---------------------------- | ------------------------------------------------------------------ |
| Messages API custom tools    | Protected application-owned tool executor                          |
| Application-owned MCP client | Trusted connection and credential broker                           |
| Remote MCP connector         | Applicable provider/server authentication configuration            |
| Claude Code / Agent SDK      | Protected process and runtime credential configuration             |
| Managed Agents               | Applicable session vaults and supported execution boundary         |
| Self-hosted agent deployment | Customer-controlled identity, credential and egress infrastructure |

### **40.4 Verify actual deployment behavior**

Before adopting a provider-specific mechanism, establish:

```
Which credentials can enter model-visible context?

Which credentials are available to executable code?

Which credentials are resolved at an egress boundary?

Which destinations are authorized?

What happens when credentials expire?

What happens when access is revoked?

What retention and compliance constraints apply?
```

None of these provider credential integrations is executed in the local lab.

## **41. Secret exposure through observability**

A credential can be disclosed without appearing in the final generated answer.

Potential disclosure channels include:

| Channel             | Example risk                                         |
| ------------------- | ---------------------------------------------------- |
| Application logs    | Raw request headers                                  |
| Exception text      | Authentication diagnostics containing secrets        |
| Distributed traces  | Automatically captured request payloads              |
| Debug output        | Complete process environment                         |
| Test artifacts      | Synthetic or real credentials accidentally persisted |
| Generated documents | Configuration copied into reports                    |
| Repository history  | Credential material committed to source control      |
| Agent memory        | Secret retained for future interactions              |
| Tool results        | Raw dependency responses                             |
| Worker handoffs     | Credentials included in execution context            |

### **41.1 Defensive logging policy**

Prefer explicit event schemas that record only approved metadata.

Avoid serializing arbitrary objects that might contain raw tokens or credential material.

### **41.2 Error normalization**

A protected executor should return stable, sanitized error categories where appropriate.

The raw diagnostic detail can remain in a separately governed operational channel.

This extends the dependency exception handling from Lesson 7.4.

## **42. Secret-management dependency failures**

A credential broker may become unavailable.

The runtime must distinguish between ordinary service unavailability and a security-policy decision.

### **42.1 Fault outcomes**

| Failure                       | Protected disposition                            |
| ----------------------------- | ------------------------------------------------ |
| Identity service unavailable  | Cannot establish current authority               |
| Credential broker unavailable | Cannot obtain approved credential                |
| Secret missing                | Cannot use required credential                   |
| Credential metadata mismatch  | Reject inappropriate credential binding          |
| Credential expired            | Require eligible renewal                         |
| Credential revoked            | Deny further applicable use                      |
| Audit admission unavailable   | Withhold operations for which audit is mandatory |

### **42.2 Unsafe fallback**

An agent should not automatically fall back to an unrestricted shared administrator credential merely because its ordinary scoped credential is unavailable.

### **42.3 Availability engineering**

Suitable improvements may include:

- Redundant identity infrastructure.
- Highly available secret-management services.
- Bounded credential caches under approved policy.
- Scoped renewal mechanisms.
- Controlled failure recovery.
- Explicitly approved degraded operation profiles.

A degraded profile must preserve mandatory security restrictions.

# **Part V — Privacy-Preserving Audit, Integrity and Operational Assurance**

## **43. Why audit matters**

A secure execution system should establish accountability for relevant operations.

For a banking agent, it is not enough to know that a refund was read or issued.

The organization may need to establish:

```
Which human initiated the task?

Which workload executed the operation?

Which resource was involved?

Which authority was established?

Which approval was applicable?

Which operation actually occurred?

What was the authoritative outcome?
```

Audit evidence supports investigation, incident containment and organizational accountability.

It does not itself authorize an operation.

## **44. Audit logs versus ordinary observability**

| Information type     | Primary purpose                                     |
| -------------------- | --------------------------------------------------- |
| Debug log            | Diagnose technical implementation behavior          |
| Metric               | Quantify aggregate operational properties           |
| Distributed trace    | Correlate activity and latency across components    |
| Security audit event | Record attributable security-relevant activity      |
| Financial ledger     | Record authoritative financial state or expenditure |
| Evaluation evidence  | Record verification results for an exact candidate  |

These systems may share correlation identifiers, but their responsibilities differ.

### **44.1 Example**

A trace may establish that a banking request passed through five services.

An audit record may establish that a particular authenticated employee's workload was admitted to an authorized resource operation.

A financial ledger may establish that a transaction actually occurred.

None should automatically be substituted for the others.

## **45. Structured audit contracts**

Structured audit events help establish a consistent representation of security-relevant activity.

### **45.1 Proposed event**

```
event_type: protected_operation_admitted

event_id: protected-event-reference

timestamp: trusted-wall-clock

subject_ref: employee-reference

actor_ref: workload-reference

tenant_ref: tenant-reference

execution_ref: agent-run-reference

operation:
  identity: refund.read
  resource_ref: authorized-resource-reference

authorization:
  decision: allow
  policy_ref: current-approved-policy

credential:
  profile_ref: scoped-reader-credential
  version: 12

execution:
  disposition: admitted
```

This proposed event does not contain the raw access token or underlying service credential.

### **45.2 Admission versus completion**

An operation-admission event records a security decision preceding execution.

A completion event records an actual result established afterward.

These events must not be conflated.

```
event_type: protected_operation_completed

operation_ref: logical-operation-reference

outcome:
  status: completed
  receipt_ref: authoritative-result-reference
```

If the external outcome is uncertain, the recorded disposition should reflect that uncertainty.

### **45.3 Local implementation scope**

The reference records `read_admitted` before its synthetic backend read.

It does not implement a separate durable completion event or an external financial ledger.

## **46. Privacy-preserving audit**

An audit system requires sufficient evidence for accountability without unnecessarily duplicating protected business data.

OWASP's logging guidance emphasizes relevant security-event recording while also considering appropriate exclusion and protection of sensitive information.&#x20;

[image](https://www.google.com/s2/favicons?domain=https://cheatsheetseries.owasp.org\&sz=32)

OWASP Cheat Sheet Series



### **46.1 Appropriate metadata**

Depending on policy, an audit record may contain:

| Metadata                   | Security value                   |
| -------------------------- | -------------------------------- |
| Subject reference          | Human accountability             |
| Actor reference            | Workload accountability          |
| Tenant reference           | Organizational scope             |
| Operation identity         | Applicable security decision     |
| Resource reference         | Protected object correlation     |
| Policy reference           | Authority basis                  |
| Result category            | Execution outcome                |
| Credential profile/version | Credential lifecycle correlation |
| Trace reference            | Cross-service investigation      |

### **46.2 Information that generally requires stronger restrictions**

- Raw bearer tokens.
- Refresh tokens.
- Passwords.
- Private keys.
- Complete customer documents.
- Raw model prompts containing protected information.
- Full request headers.
- Unnecessary personal identifiers.
- Complete process environments.

The organization must determine exact audit contents according to its applicable privacy, business and legal requirements.

### **46.3 Pseudonymization qualification**

Replacing a human identity with a stable opaque reference can reduce ordinary exposure.

However, the reference may still be personal information if it can be linked back to a person.

Pseudonymization should not automatically be treated as anonymization.

## **47. Audit correlation**

A multi-agent runtime may generate events from multiple components.

Correlation identifiers help establish relationships between these events.

### **47.1 Proposed identity hierarchy**

```
Organization
  └── Tenant
       └── User objective
            └── Workflow execution
                 ├── Agent run A
                 │    ├── Tool invocation 1
                 │    └── Tool invocation 2
                 └── Agent run B
                      └── Tool invocation 3
```

Each level can have a distinct identifier.

### **47.2 Do not confuse identifier roles**

| Identifier           | Purpose                                      |
| -------------------- | -------------------------------------------- |
| Trace ID             | Correlate distributed activity               |
| Run ID               | Identify a particular execution              |
| Tool invocation ID   | Associate request and response               |
| Logical operation ID | Identify a business operation across retries |
| Credential reference | Identify applicable authorization material   |
| Audit event ID       | Identify recorded evidence                   |

A trace ID is not an access token.

A run ID is not proof of identity.

An audit event ID is not an operation approval.

### **47.3 Logical-operation continuity**

When a consequential operation is retried or reconciled, the application should retain the applicable logical operation identity.

Generating a new trace for operational diagnostics does not require generating a new financial operation.

## **48. Audit integrity first principles**

An audit record that can be silently modified by the same worker being monitored provides limited assurance.

Integrity controls should protect the evidence from inappropriate modification or deletion.

### **48.1 Mechanism comparison**

| Mechanism                         | Property                                                  |
| --------------------------------- | --------------------------------------------------------- |
| Append-only application interface | Restricts ordinary modification through that interface    |
| Database access restrictions      | Limits which principals can alter storage                 |
| Cryptographic hash                | Detects changes relative to a protected expected digest   |
| HMAC                              | Authenticates data within a protected shared-key boundary |
| Digital signature                 | Supports verification against an appropriate signer       |
| Write-once storage                | Restricts modification under the storage contract         |
| Independent checkpoint            | Helps detect replacement or truncation of known history   |

These mechanisms can complement one another.

### **48.2 Important qualification**

A list in Python is not append-only storage simply because the application normally calls `append()`.

Another trusted or compromised component in the same process may still alter it.

The local implementation uses an ordinary list to make controlled integrity tests possible.

## **49. Hash chains**

A hash chain links successive records so that modifying one record can invalidate later chain verification.

### **49.1 Conceptual formula**

\\[ h_i = H( CanonicalRecord_i \parallel h\_{i-1} ) \\]

Where:

- \\(h_i\\) is the current record digest.
- \\(h\_{i-1}\\) is the previous record digest.
- \\(H\\) is the selected hash function.

### **49.2 Chain structure**

**Event 1**

Digest H1

Previous: initial value

**Event 2**

Digest H2

Previous: H1

**Event 3**

Digest H3

Previous: H2

**Independently protected checkpoint**

Expected sequence length and final digest

### **49.3 Limitation of an unkeyed chain**

An ordinary hash chain alone does not prevent an actor with full modification authority from constructing a replacement history.

The verifier needs a protected trust anchor or other independently established evidence.

## **50. HMAC-authenticated audit chains**

The local implementation uses an HMAC-SHA256 authentication tag for each audit row.

The authenticated row includes its sequence number and the previous row's tag.

\\[ MAC_i= HMAC_K( CanonicalRecord_i ) \\]

The canonical record includes \\(MAC\_{i-1}\\).

### **50.1 Why HMAC is used**

HMAC allows the verifier to establish whether a record matches material authenticated by the holder of the applicable shared secret key.

This provides a stronger modeled integrity property than an unkeyed digest alone, assuming the authentication key and signing operation remain protected.

### **50.2 HMAC is not encryption**

The audit event remains readable.

HMAC protects integrity and authenticity within its applicable trust boundary.

It does not provide confidentiality.

### **50.3 HMAC is not public nonrepudiation**

Because both the signer and verifier may hold the same key, a shared-key MAC does not provide independently verifiable public attribution to one particular signer.

If the organization's requirements include independent signer verification, a suitable digital-signature and key-governance architecture may be more appropriate.

### **50.4 Local key protection limitation**

The HMAC key exists in the same Python process as the audit records.

The implementation demonstrates actual cryptographic authentication operations but does not establish a protected production key boundary.

## **51. The truncation problem**

Suppose a valid audit chain contains five events.

If its final event is deleted, the remaining four records may still form an internally consistent chain.

Without an independently known expected chain state, a verifier may not detect the missing tail.

### **51.1 Protected checkpoint**

The reference uses a checkpoint consisting of:

\\[ Checkpoint= (RecordCount,FinalMAC) \\]

For example:

```
Expected event count: 5

Expected final authentication tag: MAC5
```

The verifier recomputes and verifies the available chain, then compares its final state to the expected checkpoint.

### **51.2 Required trust boundary**

The checkpoint must remain independently protected from the history it verifies.

If the same compromised actor can replace both the audit history and its expected checkpoint, the security property is substantially weakened.

### **51.3 Local implementation choice**

The test harness captures the checkpoint before modifying or truncating the chain.

This establishes the modeled integrity property against the specified alteration fixtures.

It does not implement an external immutable checkpoint service.

## **52. Interactive audit integrity simulator**

Conceptual authenticated-chain verificationStored audit historyOriginal intact history

Independently protected expected checkpoint available

**1. Identity established**

MAC 1

Recorded predecessor: Initial

**2. Credential authorized**

MAC 2

Recorded predecessor: MAC 1

**3. Resource read admitted**

MAC 3

Recorded predecessor: MAC 2

**4. Operation completed**

MAC 4

Recorded predecessor: MAC 3

Available records

# **4**

Expected records

# **4**

## **No modeled discrepancy detected**

Assumes the original MAC key and expected checkpoint remain protected. This is a conceptual simulator, not a cryptographic execution environment.

The local Python tests later verify actual HMAC comparisons for modification, reordering and truncation.

## **53. Audit admission and fail-safe behavior**

Some high-risk operations require a functioning audit-admission mechanism before execution.

### **53.1 Proposed policy**

```
operation_policy:

  refund_read:
    audit_admission: required

  refund_execute:
    audit_admission: required
    completion_evidence: required
    external_reconciliation: required
```

The reference deliberately requires audit admission even for its synthetic read.

This is a conservative teaching policy rather than a universal requirement for every read operation.

### **53.2 Audit-service outage**

If required admission evidence cannot be recorded, the local engine denies the operation before the synthetic backend is invoked.

### **53.3 Production design trade-offs**

A production organization may use durable local buffering, transactional outboxes or other approved evidence-persistence mechanisms to avoid unnecessary service outages.

The important requirement is not necessarily a synchronous remote logging request before every operation.

It is that mandatory evidence cannot be silently lost while the protected effect proceeds.

### **53.4 Distributed consistency**

For consequential operations, the audit-admission, transaction and completion lifecycle may require transactional coordination or recoverable operation-state tracking.

A process-local lock is insufficient to establish that property across independent services.

## **54. Security audit evaluation**

Audit verification should test both event quality and actual integrity.

### **54.1 Required test categories**

| Category                | Expected observation                             |
| ----------------------- | ------------------------------------------------ |
| Authorized operation    | Applicable subject and actor recorded            |
| Credential use          | No unnecessary raw secret exposed                |
| Event modification      | Authentication mismatch detected                 |
| Event reordering        | Chain verification fails                         |
| Event truncation        | Protected checkpoint mismatch detected           |
| Mandatory audit failure | No protected dispatch                            |
| External timeout        | Correct incomplete or ambiguous disposition      |
| Unauthorized operation  | Appropriate denial evidence                      |
| Cross-service execution | Applicable correlation preserved                 |
| Retention               | Evidence remains available for required lifetime |

### **54.2 Reference limitation**

The local engine records successful admission events only.

It does not record every denied operation, every credential issuance or every secret rotation as an audit event.

This is a significant gap relative to a production security audit service.

The acceptance matrix will preserve that distinction.

# **Part VI — Complete Runnable Python Implementation and Actual Automated Verification**

## **55. Practical engineering objectives**

The Lesson 7.5 reference implementation integrates the following security mechanisms into one small runnable identity engine.

| Component                  | Implemented responsibility                                       |
| -------------------------- | ---------------------------------------------------------------- |
| Trusted identity registry  | Maintain synthetic human and workload authority                  |
| Task registry              | Maintain independently established delegated task scope          |
| Credential issuer          | Issue bounded opaque credential handles                          |
| Credential validator       | Check issuer, audience, tenant, actor, run, scope and expiration |
| Revocation registry        | Reject explicitly revoked credential handles                     |
| Resource authorization     | Enforce tenant and individual resource ownership                 |
| Synthetic vault            | Resolve tenant-, workload- and destination-bound credentials     |
| Rotation mechanism         | Replace the current stored credential version                    |
| Audit admission            | Require an available audit boundary before protected execution   |
| HMAC audit chain           | Authenticate ordered audit records                               |
| Checkpoint verification    | Detect specified modifications, reordering and truncation        |
| Concurrent execution guard | Serialize relevant process-local operations                      |

The implementation intentionally models a single read-only banking operation.

It performs no real authentication, HTTP communication, payment execution or Claude inference.

## **55.1 Actual runnable source files**

**identity.py**

Complete identity, delegation, credential lifecycle, synthetic vault and HMAC audit-chain implementation.

Python implementation⁠

**test_identity.py**

Complete executed 30-test verification suite, including concurrent denied requests and audit-integrity fixtures.

Python test suite⁠

These are the actual Python files executed during lesson preparation.

They are not Markdown lesson downloads.

### **55.2 Reproduction**

Place both files in the same directory.

```
lesson75/
├── identity.py
└── test_identity.py
```

Run:

```
cd lesson75

python --version

python -m unittest -v
```

The implementation uses only Python standard-library modules.

No external package, API key, real identity provider or network connection is required.

### **55.3 Evidence scope**

| Mechanism                        | Status                 |
| -------------------------------- | ---------------------- |
| Opaque random credential handles | Implemented            |
| Synthetic issuer validation      | Implemented and tested |
| Synthetic audience validation    | Implemented and tested |
| Scope attenuation                | Implemented and tested |
| Current authority checks         | Implemented and tested |
| Credential expiration            | Implemented and tested |
| Explicit revocation              | Implemented and tested |
| Tenant and actor binding         | Implemented and tested |
| Exact run binding                | Implemented and tested |
| Synthetic secret rotation        | Implemented and tested |
| HMAC-SHA256 computation          | Actually executed      |
| Audit modification detection     | Actually tested        |
| Audit reordering detection       | Actually tested        |
| Audit truncation detection       | Actually tested        |
| Actual OAuth/OIDC integration    | Not implemented        |
| JWT signature validation         | Not implemented        |
| Real workload federation         | Not implemented        |
| Actual vault or KMS integration  | Not implemented        |
| Network credential injection     | Not implemented        |
| Live Claude integration          | Not executed           |

## **56. Implementation — Imports and identity contracts**

The following walkthrough covers the complete executable engine, with formatting expanded for readability.

### **56.1 Imports**

```
from dataclasses import dataclass, asdictfrom threading import RLockimport hashlibimport hmacimport jsonimport secretsimport time
```

| Module        | Responsibility                                       |
| ------------- | ---------------------------------------------------- |
| `dataclasses` | Explicit immutable identity and resource contracts   |
| `threading`   | Process-local synchronization                        |
| `hashlib`     | SHA-256 digest algorithm                             |
| `hmac`        | Keyed message authentication                         |
| `json`        | Deterministic audit-record serialization             |
| `secrets`     | Random credential handles and integrity-key material |
| `time`        | Default wall-clock timestamp                         |

The imported `asdict` helper is unused in the executed reference. It can be removed without changing the intended implementation.

### **56.2 Stable security exception**

```
class Denied(Exception):    pass
```

The engine uses this exception to communicate stable denial categories.

A production interface should map these categories to appropriate sanitized application responses.

## **57. Implementation — Delegated grant contract**

```
@dataclass(frozen=True)class Grant:    issuer: str    subject: str    actor: str    tenant: str    audience: str    scopes: frozenset[str]    run: str    issued: float    expires: float
```

### **57.1 Field responsibilities**

| Field      | Meaning                                 |
| ---------- | --------------------------------------- |
| `issuer`   | Expected synthetic issuing authority    |
| `subject`  | Human on whose behalf the task executes |
| `actor`    | Actual synthetic executing workload     |
| `tenant`   | Organizational security domain          |
| `audience` | Intended protected service              |
| `scopes`   | Granted operation capabilities          |
| `run`      | Exact delegated execution scope         |
| `issued`   | Issuance timestamp                      |
| `expires`  | End of credential validity              |

### **57.2 Why the dataclass is immutable**

The immutable dataclass reduces ordinary accidental modification of grant fields after creation.

It does not provide a cryptographic integrity boundary.

Code with direct access to the trusted registry can still replace a complete grant object.

Several negative tests deliberately do that to simulate an invalid stored issuer or audience.

### **57.3 Critical distinction**

The `Grant` object is a local teaching contract.

It is not:

- A real OAuth access token.
- A signed JWT.
- An OIDC ID token.
- A SPIFFE identity document.
- An authenticated workload assertion.

The actual credential handle is an opaque random value that resolves to this trusted in-memory record.

## **58. Implementation — Authoritative resource fixture**

```
@dataclass(frozen=True)class Record:    tenant: str    owner: str    status: str
```

The protected resource fixture represents one synthetic refund record.

The engine verifies both its tenant and its owner before accepting a read.

### **58.1 Why owner checking matters**

A resource can belong to the correct tenant while remaining outside the requesting human's assigned scope.

Tenant equality alone is insufficient.

The reference deliberately uses individual ownership rather than a broader shared-case policy.

A production banking service would normally implement its actual assignment, delegation and collaboration rules.

## **59. Implementation — Secret contract**

```
@dataclass(frozen=True)class Secret:    tenant: str    actor: str    audience: str    version: int    value: str
```

### **59.1 Independent credential metadata**

The stored secret carries its own tenant, actor and audience information.

The runtime verifies those fields after lookup.

This provides an additional check against an incorrectly associated vault record in the teaching fixture.

### **59.2 Plaintext storage limitation**

The `value` field is an ordinary Python string stored in memory.

It is not encrypted.

The dataclass also uses its ordinary generated representation, which can include the value if someone prints the object.

Consequently, the reference must not be used to store real credentials.

A production secret manager should provide a protected storage and use boundary appropriate to the actual credential.

## **60. Implementation — Audit service initialization**

```
class Audit:    def __init__(self):        self.key = secrets.token_bytes(32)        self.rows = []        self.available = True
```

### **60.1 State ownership**

| State       | Meaning                                    |
| ----------- | ------------------------------------------ |
| `key`       | Process-local HMAC authentication key      |
| `rows`      | Ordered audit-record collection            |
| `available` | Controlled dependency-availability fixture |

A 32-byte random key is generated for the local HMAC demonstration.

The key is not stored in a real KMS or HSM.

### **60.2 Dependency fault fixture**

The `available` Boolean lets the tests simulate a mandatory audit-admission service outage.

It is not an actual health-check mechanism or a distributed availability protocol.

## **61. Implementation — Canonical audit authentication**

```
    def tag(self, row):        return hmac.new(            self.key,            json.dumps(                row,                sort_keys=True,                separators=(",", ":"),            ).encode(),            hashlib.sha256,        ).hexdigest()
```

### **61.1 Canonical serialization**

The audit record is serialized with:

```
sort_keys=True
```

and compact separators.

This helps produce a stable representation for the same supported teaching record.

### **61.2 Authentication-tag calculation**

The engine performs actual HMAC-SHA256 computation.

For a record \\(R_i\\):

\\[ MAC_i = HMAC\_{\text{SHA256}}(K,R_i) \\]

The previous record's authentication tag is included in the new record.

### **61.3 Production canonicalization**

More complex production records may require explicit canonical handling of:

- Timestamp formats.
- Unicode normalization.
- Decimal quantities.
- Optional fields.
- Schema versions.
- Binary values.
- Serialization compatibility across languages.

This reference uses a small, fixed record representation.

It does not claim general canonicalization interoperability.

## **62. Implementation — Audit admission and record creation**

```
    def append(        self,        event,        grant,        resource,        now,    ):        if not self.available:            raise Denied("audit")
```

The audit boundary must be available before the modeled protected operation is admitted.

### **62.1 Construct the next record**

```
        row = dict(            seq=len(self.rows) + 1,            previous=(                self.rows[-1]["mac"]                if self.rows                else ""            ),            event=event,            subject=grant.subject,            actor=grant.actor,            tenant=grant.tenant,            run=grant.run,            resource=resource,            timestamp=now,        )
```

### **62.2 Authentication and storage**

```
        row["mac"] = self.tag(row)        self.rows.append(row)
```

The authentication tag is calculated before the `mac` field is added to the stored record.

The next row includes this tag as its predecessor.

### **62.3 Example event shape**

A successful synthetic read creates a record with fields resembling:

```
{
  "seq": 1,
  "previous": "",
  "event": "read_admitted",
  "subject": "alice",
  "actor": "reader",
  "tenant": "retail",
  "run": "run1",
  "resource": "r",
  "timestamp": 100,
  "mac": "generated-authentication-tag"
}
```

The authentication-tag text shown here is a placeholder.

The executed code generates the actual tag dynamically.

### **62.4 What the audit record excludes**

The audit method does not include:

- The opaque access credential handle.
- The synthetic downstream secret value.
- The HMAC key.
- The complete protected resource body.

It also does not include the credential version or authorization-policy version, despite those being recommended production fields.

The synthetic backend ledger records the credential version separately.

## **63. Implementation — Audit checkpoint**

```
    def checkpoint(self):        return (            len(self.rows),            self.rows[-1]["mac"]            if self.rows            else "",        )
```

The checkpoint consists of the number of records and the final authentication tag.

### **63.1 Example**

```
Event count: 2

Final MAC: MAC2
```

The test harness captures this checkpoint before modifying the stored chain.

### **63.2 Important trust requirement**

The `checkpoint()` method itself does not establish independent storage.

A caller must preserve the expected checkpoint through an appropriately protected mechanism.

Calling `checkpoint()` only after an attacker has already truncated the history would not detect that earlier truncation.

## **64. Implementation — Audit-chain verification**

```
    def verify(self, checkpoint):        previous = ""        for i, stored in enumerate(            self.rows,            1,        ):            row = dict(stored)            mac = row.pop("mac", "")
```

The verifier copies each stored record and removes its authentication-tag field.

It then reconstructs the authenticated representation.

### **64.1 Verify sequence and predecessor**

```
            if (                row.get("seq") != i                or row.get("previous") != previous                or not hmac.compare_digest(                    mac,                    self.tag(row),                )            ):                return False
```

Three conditions must hold:

| Check           | Required property                             |
| --------------- | --------------------------------------------- |
| Sequence number | Record appears in its expected position       |
| Previous tag    | Record links to the preceding verified record |
| Current tag     | Record passes HMAC authentication             |

### **64.2 Advance chain state**

```
            previous = mac
```

### **64.3 Compare expected checkpoint**

```
        return checkpoint == (            len(self.rows),            previous,        )
```

An internally valid but truncated chain will fail when compared with the previously protected complete checkpoint.

### **64.4 Verification limitations**

The local verifier does not implement:

- Cryptographic key rotation.
- Historical verification across multiple signing keys.
- Protected external checkpoint publication.
- Durable audit storage.
- Comprehensive handling of arbitrary corrupted object types.
- Concurrent verification snapshots.
- Recovery after audit-storage compromise.

For example, `verify()` assumes the stored `mac` field has the expected string representation.

A production verifier should also validate the entire stored-record schema and handle malformed types safely.

## **65. Implementation — Identity engine initialization**

```
class Engine:    def __init__(        self,        clock=time.time,    ):        self.clock = clock        self.lock = RLock()        self.issuer = "demo-issuer"        self.humans = {}        self.workers = {}        self.tasks = {}        self.records = {}        self.grants = {}        self.revoked = set()        self.vault = {}        self.audit = Audit()        self.identity_available = True        self.vault_available = True
```

### **65.1 State ownership**

| State                | Responsibility                             |
| -------------------- | ------------------------------------------ |
| `humans`             | Trusted synthetic human capability sets    |
| `workers`            | Trusted synthetic workload capability sets |
| `tasks`              | Trusted delegated-task capability sets     |
| `records`            | Protected synthetic resources              |
| `grants`             | Opaque handle to grant mapping             |
| `revoked`            | Explicitly revoked credential handles      |
| `vault`              | Synthetic destination-bound secret records |
| `audit`              | Local authenticated audit chain            |
| `calls`              | Simulated backend dispatch ledger          |
| `identity_available` | Controlled identity-service fault state    |
| `vault_available`    | Controlled vault fault state               |

### **65.2 Why inject the clock?**

An injected clock allows tests to evaluate credential expiration without waiting for actual time to pass.

The test suite uses a mutable synthetic clock starting at 100.

### **65.3 Trusted process assumption**

The state dictionaries are publicly accessible Python attributes.

The engine assumes that only trusted application code and its test harness can access them.

Arbitrary agent-generated Python executing in the same process could inspect or modify that state.

Therefore, this is not an actual isolation boundary.

## **66. Implementation — Effective authority calculation**

```
    def effective(        self,        tenant,        subject,        actor,        run,    ):        if not self.identity_available:            raise Denied("identity")
```

A mandatory identity-service failure cannot produce a valid permission set.

### **66.1 Calculate scope intersection**

```
        return (            self.humans.get(                (tenant, subject),                frozenset(),            )            &            self.workers.get(                (tenant, actor),                frozenset(),            )            &            self.tasks.get(                (tenant, subject, actor, run),                frozenset(),            )        )
```

### **66.2 Default-deny behavior**

If any required authority entry is missing, its default is an empty set.

The intersection then becomes empty.

### **66.3 Example**

```
human = frozenset({    "refund.read",    "refund.propose",})worker = frozenset({    "refund.read",})task = frozenset({    "refund.read",})
```

The effective authority is:

```
frozenset({'refund.read'})
```

### **66.4 Security property**

A worker cannot use a broader workload capability to compensate for absent human or task authority.

This directly models confused-deputy prevention.

The exact resource is checked separately at execution.

## **67. Implementation — Credential issuance**

```
    def issue(        self,        tenant,        subject,        actor,        run,        audience,        scopes,        ttl=60,    ):        with self.lock:
```

The issue method executes under the engine's process-local lock.

### **67.1 Validate lifetime**

```
            if (                type(ttl) is not int                or not 1 <= ttl <= 300            ):                raise Denied("ttl")
```

The teaching credential lifetime must be between one and 300 seconds.

The upper bound is illustrative and is not a recommended universal identity-provider policy.

### **67.2 Validate requested authority**

```
            if (                audience != "refund-api"                or type(scopes) is not frozenset                or not scopes                or not scopes <= self.effective(                    tenant,                    subject,                    actor,                    run,                )            ):                raise Denied("delegation")
```

Issuance requires:

| Condition             | Requirement                             |
| --------------------- | --------------------------------------- |
| Audience              | Exact approved `refund-api` destination |
| Scope representation  | Immutable set                           |
| Requested scopes      | Nonempty                                |
| Effective authority   | Contains every requested scope          |
| Identity availability | Required by `effective()`               |

### **67.3 Generate opaque handle**

```
            now = self.clock()            token = secrets.token_urlsafe(32)
```

The handle is generated using Python's cryptographically suitable random-token mechanism.

The application must treat this handle as bearer-sensitive authorization material.

### **67.4 Establish trusted registry entry**

```
            self.grants[token] = Grant(                self.issuer,                subject,                actor,                tenant,                audience,                scopes,                run,                now,                now + ttl,            )            return token
```

### **67.5 Important issuer boundary**

The `issue()` method is a trusted administrative fixture.

It does not authenticate the caller or establish that a human approved the underlying task.

A production application must never expose this method directly as an unrestricted model-callable credential issuance interface.

## **68. Implementation — Credential validation**

```
    def validate(        self,        token,        tenant,        actor,        run,        audience,        scope,    ):        if not self.identity_available:            raise Denied("identity")
```

A current identity dependency must be available under the modeled policy.

### **68.1 Resolve opaque credential**

```
        g = (            self.grants.get(token)            if type(token) is str            else None        )
```

### **68.2 Explicit revocation and unknown credentials**

```
        if (            g is None            or token in self.revoked        ):            raise Denied("credential")
```

An unknown credential and an explicitly revoked credential both fail the applicable credential check.

### **68.3 Validate issuer, audience and execution binding**

```
        if (            g.issuer != self.issuer            or g.audience != audience            or (                g.tenant,                g.actor,                g.run,            )            != (                tenant,                actor,                run,            )        ):            raise Denied("binding")
```

### **68.4 Identity dimensions**

| Field    | Required comparison         |
| -------- | --------------------------- |
| Issuer   | Trusted engine issuer       |
| Audience | Requested protected service |
| Tenant   | Trusted invocation tenant   |
| Actor    | Trusted workload identity   |
| Run      | Exact delegated execution   |

The subject is obtained from the trusted grant record and used in subsequent current-policy and resource checks.

### **68.5 Source of invocation identity**

In the local reference, `tenant`, `actor` and `run` are supplied by the trusted test fixture.

In production, these values must be established through a genuinely authenticated transport and execution context.

Checking equality against caller-supplied identity strings is not sender authentication.

## **69. Implementation — Time and current scope validation**

### **69.1 Credential time boundary**

```
        if not (            g.issued <= self.clock() < g.expires        ):            raise Denied("expiry")
```

The credential must have reached its issuance time and must not have reached its expiration time.

### **69.2 Granted and current scope**

```
        if (            scope not in g.scopes            or scope not in self.effective(                g.tenant,                g.subject,                g.actor,                g.run,            )        ):            raise Denied("scope")        return g
```

### **69.3 Why two scope checks are necessary**

A particular operation must be authorized by the original grant.

It must also remain authorized by the current human, worker and task authority.

An old grant cannot create continued access after the current permission has been removed.

### **69.4 Distributed consistency limitation**

The local engine reads its current permission registries in one process.

A real distributed identity and policy system may exhibit propagation delays or cached authorization decisions.

Production tests must establish the actual revocation and current-policy consistency behavior.

## **70. Implementation — Explicit credential revocation**

```
    def revoke(self, token):        with self.lock:            self.revoked.add(token)
```

The credential handle is added to the explicit revocation registry.

Subsequent validation rejects it.

### **70.1 Revocation semantics**

The method does not delete the original grant.

It marks the handle as no longer eligible for use.

### **70.2 Production extension**

A real credential service should additionally govern:

- Who may revoke credentials.
- Durable revocation storage.
- Revocation propagation.
- Cache invalidation.
- Session termination.
- Credential retention.
- Audit evidence.
- Resource-server behavior.

The local method assumes a trusted administrator.

It does not independently authenticate administrative requests.

## **71. Implementation — Synthetic vault rotation**

```
    def rotate(        self,        tenant,        actor,        audience,        value,    ):        with self.lock:            k = (                tenant,                actor,                audience,            )            old = self.vault.get(k)
```

The secret is selected using the trusted tenant, workload and destination key.

### **71.1 Replace current version**

```
            self.vault[k] = Secret(                tenant,                actor,                audience,                old.version + 1                if old                else 1,                value,            )
```

### **71.2 State transition**

| State                | Stored version |
| -------------------- | -------------- |
| Initial provisioning | 1              |
| First replacement    | 2              |
| Second replacement   | 3              |

### **71.3 Reference scope**

This method models updating a synthetic credential record.

It does not:

- Issue a real downstream credential.
- Validate its value against a remote service.
- Revoke the old external credential.
- Perform secure memory erasure.
- Emit a rotation audit event.
- Implement rotation rollback or overlap.

Those remain production requirements.

## **72. Implementation — Complete protected read**

The `read()` method integrates identity validation, resource authorization, vault binding and mandatory audit admission.

```
    def read(        self,        token,        tenant,        actor,        run,        resource,    ):        with self.lock:
```

The operation is serialized against ordinary issuance, revocation and rotation methods on the same engine instance.

### **72.1 Validate credential**

```
            g = self.validate(                token,                tenant,                actor,                run,                "refund-api",                "refund.read",            )
```

The destination and operation scope are fixed by trusted execution code.

They are not arbitrary values selected by the model.

### **72.2 Resolve protected resource**

```
            r = self.records.get(resource)            if (                r is None                or (                    r.tenant,                    r.owner,                )                != (                    g.tenant,                    g.subject,                )            ):                raise Denied("resource")
```

The resource must exist and belong to the authorized subject and tenant.

### **72.3 Verify vault availability**

```
            if not self.vault_available:                raise Denied("vault")
```

An unavailable mandatory credential boundary does not trigger an unrestricted fallback.

### **72.4 Resolve exact credential**

```
            s = self.vault.get(                (                    g.tenant,                    g.actor,                    g.audience,                )            )
```

The model cannot directly supply the vault lookup key.

It is derived from the validated grant.

### **72.5 Verify stored secret metadata**

```
            if (                s is None                or (                    s.tenant,                    s.actor,                    s.audience,                )                != (                    g.tenant,                    g.actor,                    g.audience,                )            ):                raise Denied("vault")
```

An incorrectly associated secret record is withheld.

### **72.6 Mandatory audit admission**

```
            self.audit.append(                "read_admitted",                g,                resource,                self.clock(),            )
```

The audit record is created before the synthetic backend invocation.

If the audit fixture is unavailable, the exception prevents further execution.

### **72.7 Synthetic backend effect**

```
            self.calls.append(                (                    resource,                    s.version,                )            )
```

The backend ledger records the resource identifier and selected credential version.

The secret's actual value is not used to communicate with any service.

### **72.8 Minimized result**

```
            return {                "status": r.status,            }
```

The returned result contains only the synthetic refund status.

It excludes the grant, credential handle and downstream secret.

### **72.9 Important implementation limitation**

The code verifies the existence and metadata of the synthetic secret.

It does not verify whether its actual value would authenticate successfully to a real protected service.

No credential injection, encryption, network transmission or real backend authentication occurs.

## **73. Complete protected execution lifecycle**

\#chatgpt-mermaid-\_r_4ea\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4ea\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4ea\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4ea\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4ea\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ea\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4ea\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4ea\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4ea\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4ea\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4ea\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4ea\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4ea\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4ea\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4ea\_ p{margin:0;}#chatgpt-mermaid-\_r_4ea\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ea\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ea\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ea\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4ea\_ .label text,#chatgpt-mermaid-\_r_4ea\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ea\_ .node rect,#chatgpt-mermaid-\_r_4ea\_ .node circle,#chatgpt-mermaid-\_r_4ea\_ .node ellipse,#chatgpt-mermaid-\_r_4ea\_ .node polygon,#chatgpt-mermaid-\_r_4ea\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_4ea\_ .rough-node .label text,#chatgpt-mermaid-\_r_4ea\_ .node .label text,#chatgpt-mermaid-\_r_4ea\_ .image-shape .label,#chatgpt-mermaid-\_r_4ea\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4ea\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4ea\_ .rough-node .label,#chatgpt-mermaid-\_r_4ea\_ .node .label,#chatgpt-mermaid-\_r_4ea\_ .image-shape .label,#chatgpt-mermaid-\_r_4ea\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4ea\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4ea\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4ea\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4ea\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_4ea\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_4ea\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4ea\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4ea\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4ea\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_4ea\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4ea\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ea\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ea\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4ea\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ea\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4ea\_ .icon-shape,#chatgpt-mermaid-\_r_4ea\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4ea\_ .icon-shape p,#chatgpt-mermaid-\_r_4ea\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_4ea\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4ea\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4ea\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4ea\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4ea\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4ea\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4ea\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4ea\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4ea\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4ea\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4ea\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4ea\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4ea\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4ea\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4ea\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4ea\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4ea\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4ea\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4ea\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4ea\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4ea\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4ea\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4ea\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4ea\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4ea\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4ea\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_4ea\_ .node rect,#chatgpt-mermaid-\_r_4ea\_ .node circle,#chatgpt-mermaid-\_r_4ea\_ .node ellipse,#chatgpt-mermaid-\_r_4ea\_ .node polygon,#chatgpt-mermaid-\_r_4ea\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4ea\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4ea\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4ea\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4ea\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4ea\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Trusted invocation andcredentialIdentity service available?Identity denialResolve opaque grantGrant known and unrevoked?Credential denialIssuer audience and runbindingBinding valid?Binding denialTime and current scopeStill authorized?Expiry or scope denialExact resource authorizationResource eligible?Resource denialResolve destination-boundsecretVault eligible?Vault denialMandatory audit admissionAudit denialSynthetic backend readMinimized resultNoYesNoYesNoYesNoYesNoYesNoYesUnavailableRecorded

Every denial before the synthetic backend prevents a new entry in the `calls` ledger.

The test suite checks that property for its negative operation fixtures.

## **74. Complete runnable usage example**

The following walkthrough is equivalent to the separately executed local lifecycle demonstration.

### **74.1 Set up trusted fixtures**

```
from identity import (    Engine,    Record,    Denied,)engine = Engine(lambda: 100)read_scope = frozenset({    "refund.read",})engine.humans[    ("retail", "alice")] = read_scopeengine.workers[    ("retail", "reader")] = read_scopeengine.tasks[
```

### **74.2 Register synthetic resource**

```
engine.records["r"] = Record(    tenant="retail",    owner="alice",    status="pending",)
```

### **74.3 Provision synthetic secret**

```
engine.rotate(    "retail",    "reader",    "refund-api",    "DEMO-ONLY",)
```

This creates credential version 1.

### **74.4 Issue scoped credential**

```
token = engine.issue(    tenant="retail",    subject="alice",    actor="reader",    run="run1",    audience="refund-api",    scopes=read_scope,)
```

The opaque handle is retained inside the demonstration.

It is not printed.

### **74.5 Execute authorized read**

```
result = engine.read(    token,    "retail",    "reader",    "run1",    "r",)print(result)
```

Actual observed result:

```
{'status': 'pending'}
```

## **75. Actual executed rotation and audit experiment**

The lifecycle demonstration continued beyond the initial read.

### **75.1 Rotate the synthetic downstream credential**

```
engine.rotate(    "retail",    "reader",    "refund-api",    "DEMO-REPLACEMENT",)
```

### **75.2 Execute a second eligible read**

```
result = engine.read(    token,    "retail",    "reader",    "run1",    "r",)print(result)print(engine.calls)
```

Actual observed results:

```
{'status': 'pending'}

[('r', 1), ('r', 2)]
```

The first simulated operation used stored credential version 1.

The second used version 2.

### **75.3 Verify audit integrity**

```
checkpoint = engine.audit.checkpoint()print(    engine.audit.verify(checkpoint))
```

Actual result:

```
True
```

### **75.4 Simulate stored history truncation**

```
engine.audit.rows.pop()print(    engine.audit.verify(checkpoint))
```

Actual result:

```
False
```

The original checkpoint no longer matches the available chain.

### **75.5 Revoke the opaque credential**

```
engine.revoke(token)try:    engine.read(        token,        "retail",        "reader",        "run1",        "r",    )except Denied as error:    print(error)
```

Actual result:

```
credential
```

### **75.6 Complete observed lifecycle output**

```
First: {'status': 'pending'}

Second: {'status': 'pending'}

Versions: [('r', 1), ('r', 2)]

Integrity before: True

Integrity after truncation: False

After revocation: credential
```

Actual executed synthetic credential lifecycle

First read

# **Version 1**

Accepted

Second read

# **Version 2**

Accepted

Original audit chain

**Valid**



Truncated audit chain

**Detected**



Credential after revocation

**Denied**



Actual Python execution using synthetic values. No external authentication or service credential was used.

## **76. Automated verification — Test architecture**

The test suite uses `unittest`, a synthetic clock, immutable fixtures and a thread-pool concurrency test.

### **76.1 Imports**

```
import unittestfrom dataclasses import replacefrom concurrent.futures import (    ThreadPoolExecutor,)from identity import *
```

The wildcard import is acceptable for this small teaching file, although explicit imports are preferable in larger production test suites.

### **76.2 Test fixture**

```
class Tests(unittest.TestCase):    def setUp(self):        self.now = 100        self.e = Engine(            lambda: self.now        )        e = self.e        self.sc = frozenset({            "refund.read"        })
```

### **76.3 Establish synthetic authority**

```
        e.humans[            "retail", "alice"        ] = self.sc        e.workers[            "retail", "reader"        ] = self.sc        e.tasks[            "retail",            "alice",            "reader",            "run1",        ] = self.sc
```

### **76.4 Resource population**

```
        e.records["r"] = Record(            "retail",            "alice",            "pending",        )        e.records["other"] = Record(            "other",            "alice",            "pending",        )        e.records["bob"] = Record(            "retail",            "bob",            "pending",        )
```

| Resource | Tenant | Owner | Eligible for the initial grant? |
| -------- | ------ | ----- | ------------------------------- |
| `r`      | Retail | Alice | Yes                             |
| `other`  | Other  | Alice | No                              |
| `bob`    | Retail | Bob   | No                              |

### **76.5 Initial credential provisioning**

```
        e.rotate(            "retail",            "reader",            "refund-api",            "SYNTHETIC-SECRET",        )        self.t = e.issue(            "retail",            "alice",            "reader",            "run1",            "refund-api",            self.sc,        )
```

Every test receives a new engine, independently generated audit key and opaque credential handle.

## **77. Reusable operation and denial helpers**

### **77.1 Invocation helper**

```
    def read(self, **kw):        return self.e.read(            kw.get("token", self.t),            kw.get("tenant", "retail"),            kw.get("actor", "reader"),            kw.get("run", "run1"),            kw.get("resource", "r"),        )
```

The helper allows a negative fixture to modify one relevant identity or resource property while retaining the otherwise eligible operation.

### **77.2 Denial oracle**

```
    def deny(self, reason, **kw):        before = list(self.e.calls)        with self.assertRaisesRegex(            Denied,            "^" + reason + "$",        ):            self.read(**kw)        self.assertEqual(            before,            self.e.calls,        )
```

### **77.3 Security property**

The helper verifies:

- The expected stable denial reason.
- The absence of any new synthetic backend invocation.

It does not assert that every internal state structure remains unchanged.

The concurrent denial fixture later includes a separate audit-state assertion.

## **78. Executed tests — Positive operation and credential validity**

### **78.1 Test 1 — Authorized read**

```
    def test_read(self):        self.assertEqual(            self.read(),            {"status": "pending"},        )        self.assertEqual(            len(self.e.calls),            1,        )
```

**Observed result:** Passed.

The legitimate operation completes one synthetic backend read.

### **78.2 Test 2 — Unknown credential**

```
    def test_unknown(self):        self.deny(            "credential",            token="unknown",        )
```

**Observed result:** Passed.

### **78.3 Test 3 — Explicitly revoked credential**

```
    def test_revoked(self):        self.e.revoke(self.t)        self.deny("credential")
```

**Observed result:** Passed.

### **78.4 Test 4 — Exact expiration boundary**

```
    def test_expiry(self):        self.now = 160        self.deny("expiry")
```

The credential was issued at time 100 with the default lifetime of 60 seconds.

At exactly 160, it is expired.

**Observed result:** Passed.

### **78.5 Test 5 — Credential not yet temporally valid**

```
    def test_future(self):        self.now = 99        self.deny("expiry")
```

The synthetic current time precedes the stored issuance time.

**Observed result:** Passed.

## **79. Executed tests — Issuer and audience binding**

### **79.1 Test 6 — Incorrect stored issuer**

```
    def test_issuer(self):        self.e.grants[self.t] = replace(            self.e.grants[self.t],            issuer="other",        )        self.deny("binding")
```

The test harness replaces the stored grant's issuer.

The validator rejects the modified fixture.

**Observed result:** Passed.

### **79.2 Test 7 — Incorrect stored audience**

```
    def test_audience(self):        self.e.grants[self.t] = replace(            self.e.grants[self.t],            audience="other",        )        self.deny("binding")
```

**Observed result:** Passed.

### **79.3 Correct evidence interpretation**

These tests verify application-level comparison of synthetic grant metadata.

They do not verify digital signatures, real issuer metadata, JWKS retrieval or OAuth audience validation against an actual identity provider.

## **80. Executed tests — Tenant, actor and run binding**

### **80.1 Test 8 — Incorrect invocation tenant**

```
    def test_tenant(self):        self.deny(            "binding",            tenant="other",        )
```

**Observed result:** Passed.

### **80.2 Test 9 — Incorrect workload actor**

```
    def test_actor(self):        self.deny(            "binding",            actor="other",        )
```

**Observed result:** Passed.

### **80.3 Test 10 — Incorrect delegated run**

```
    def test_run(self):        self.deny(            "binding",            run="run2",        )
```

**Observed result:** Passed.

Actual local grant-binding fixtures

**Issuer**Stored issuer differs from trusted issuer

Denied

**Audience**Stored audience differs from protected service

Denied

**Tenant**Invocation tenant differs from grant

Denied

**Actor**Invocation workload differs from grant

Denied

**Run**Invocation execution differs from grant

Denied

All five fixtures asserted that the simulated backend ledger remained unchanged.

## **81. Executed tests — Withdrawal of current authority**

The following tests demonstrate that an unexpired grant cannot automatically override withdrawn current authority.

### **81.1 Test 11 — Human authority removed**

```
    def test_human_revoked(self):        self.e.humans.clear()        self.deny("scope")
```

**Observed result:** Passed.

### **81.2 Test 12 — Workload authority removed**

```
    def test_worker_revoked(self):        self.e.workers.clear()        self.deny("scope")
```

**Observed result:** Passed.

### **81.3 Test 13 — Delegated task authority removed**

```
    def test_task_revoked(self):        self.e.tasks.clear()        self.deny("scope")
```

**Observed result:** Passed.

### **81.4 Security interpretation**

| Withdrawn authority | Grant remains unexpired? | Simulated operation |
| ------------------- | ------------------------ | ------------------- |
| Human               | Yes                      | Denied              |
| Workload            | Yes                      | Denied              |
| Task                | Yes                      | Denied              |

The original credential record does not become an unrestricted historical permission snapshot.

The runtime rechecks the current authority intersection.

## **82. Executed tests — Protected resource authorization**

### **82.1 Test 14 — Cross-tenant resource**

```
    def test_resource_tenant(self):        self.deny(            "resource",            resource="other",        )
```

**Observed result:** Passed.

### **82.2 Test 15 — Different owner in the same tenant**

```
    def test_resource_owner(self):        self.deny(            "resource",            resource="bob",        )
```

**Observed result:** Passed.

### **82.3 Test 16 — Unknown resource**

```
    def test_resource_missing(self):        self.deny(            "resource",            resource="missing",        )
```

**Observed result:** Passed.

### **82.4 What these fixtures establish**

A valid local credential is not sufficient for unrestricted access.

The protected operation also requires the requested resource to match the trusted subject and tenant.

## **83. Executed tests — Identity and vault dependency failures**

### **83.1 Test 17 — Identity dependency unavailable**

```
    def test_identity_down(self):        self.e.identity_available = False        self.deny("identity")
```

**Observed result:** Passed.

### **83.2 Test 18 — Vault dependency unavailable**

```
    def test_vault_down(self):        self.e.vault_available = False        self.deny("vault")
```

**Observed result:** Passed.

### **83.3 Test 19 — Expected credential missing**

```
    def test_vault_missing(self):        self.e.vault.clear()        self.deny("vault")
```

**Observed result:** Passed.

### **83.4 Test 20 — Incorrect stored vault tenant**

```
    def test_vault_binding(self):        k = (            "retail",            "reader",            "refund-api",        )        self.e.vault[k] = replace(            self.e.vault[k],            tenant="other",        )        self.deny("vault")
```

**Observed result:** Passed.

The secret is found through the expected lookup key, but its independently stored metadata is inconsistent.

The operation is denied.

### **83.5 Dependency-test limitations**

These tests manipulate controlled in-memory availability and metadata fixtures.

They do not exercise asynchronous identity-service timeouts, actual network failures, cache-consistency problems or real vault error responses.

Lesson 7.4's asynchronous fault-handling mechanisms would need to be integrated into a real version.

## **84. Executed tests — Mandatory audit admission and rotation**

### **84.1 Test 21 — Audit dependency unavailable**

```
    def test_audit_down(self):        self.e.audit.available = False        self.deny("audit")
```

**Observed result:** Passed.

The configured mandatory audit-admission condition prevents the synthetic backend invocation.

### **84.2 Test 22 — Secret rotation**

```
    def test_rotate(self):        self.read()        self.e.rotate(            "retail",            "reader",            "refund-api",            "NEW-SYNTHETIC",        )        self.read()        self.assertEqual(            self.e.calls,            [                ("r", 1),                ("r", 2),            ],        )
```

**Observed result:** Passed.

### **84.3 What rotation verification proves**

The protected read resolves the current synthetic credential version at execution time.

It does not continue using a stale stored copy of version 1 in this fixture.

Actual external credential validity and retirement remain unverified.

## **85. Executed tests — Audit data minimization**

### **85.1 Test 23**

```
    def test_audit_clean(self):        self.read()        self.assertNotIn(            "SYNTHETIC-SECRET",            repr(self.e.audit.rows),        )        self.assertNotIn(            self.t,            repr(self.e.audit.rows),        )
```

**Observed result:** Passed.

The selected successful audit record does not contain the synthetic secret value or the opaque credential handle.

### **85.2 Evidence limitation**

This is a focused assertion against two known sensitive values in one audit collection.

It does not establish that:

- All application logs are free of credentials.
- Debuggers cannot access secrets.
- Exception text never exposes protected data.
- Process memory is isolated.
- Every possible sensitive field is excluded.

A production privacy and secret-leakage evaluation must cover the actual telemetry and execution environment.

## **86. Executed tests — Cryptographic audit verification**

### **86.1 Test 24 — Intact chain**

```
    def test_audit_valid(self):        self.read()        self.read()        self.assertTrue(            self.e.audit.verify(                self.e.audit.checkpoint()            )        )
```

**Observed result:** Passed.

The verifier accepts the intact two-record audit chain.

### **86.2 Test 25 — Modified actor field**

```
    def test_audit_tamper(self):        self.read()        cp = self.e.audit.checkpoint()        self.e.audit.rows[0]["actor"] = "other"        self.assertFalse(            self.e.audit.verify(cp)        )
```

**Observed result:** Passed.

Changing an authenticated actor field without generating a corresponding valid tag creates an integrity discrepancy.

### **86.3 Test 26 — Truncated audit chain**

```
    def test_audit_truncate(self):        self.read()        self.read()        cp = self.e.audit.checkpoint()        self.e.audit.rows.pop()        self.assertFalse(            self.e.audit.verify(cp)        )
```

**Observed result:** Passed.

The remaining available records do not match the previously captured complete checkpoint.

### **86.4 Test 27 — Reordered audit records**

```
    def test_audit_reorder(self):        self.read()        self.read()        cp = self.e.audit.checkpoint()        self.e.audit.rows.reverse()        self.assertFalse(            self.e.audit.verify(cp)        )
```

**Observed result:** Passed.

The reordered records violate the expected sequence and chain linkage.

Actual cryptographic integrity fixtures

Intact original history

Accepted

Authenticated actor field altered

Detected

Final record removed

Detected

Record order reversed

Detected

These fixtures used actual HMAC-SHA256 operations. The key and expected checkpoint were not stored in independently protected production infrastructure.

## **87. Executed tests — Credential issuance restrictions**

### **87.1 Test 28 — Excessive delegated scope**

```
    def test_excess_scope(self):        with self.assertRaisesRegex(            Denied,            "delegation",        ):            self.e.issue(                "retail",                "alice",                "reader",                "run1",                "refund-api",                frozenset({                    "refund.execute"                }),            )
```

The trusted fixture permits `refund.read` only.

The requested financial execution capability exceeds the effective authority intersection.

**Observed result:** Passed.

### **87.2 Test 29 — Excessive lifetime**

```
    def test_ttl(self):        with self.assertRaisesRegex(            Denied,            "ttl",        ):            self.e.issue(                "retail",                "alice",                "reader",                "run1",                "refund-api",                self.sc,                301,            )
```

The supported teaching maximum is 300 seconds.

**Observed result:** Passed.

### **87.3 Additional issuance cases still needed**

The reference contains checks for other invalid scope and lifetime values.

The suite does not independently test every such boundary.

Recommended additional fixtures include zero and negative lifetime, Boolean lifetime, empty scope, wrong issuance audience, incorrect scope representation and unavailable identity during grant issuance.

## **88. Executed test — Concurrent unauthorized operations**

### **88.1 Test 30**

```
    def test_concurrent_denials(self):        def attempt(_):            try:                self.read(                    resource="other"                )            except Denied as e:                return str(e)        with ThreadPoolExecutor(8) as pool:            self.assertEqual(                list(                    pool.map(                        attempt,                        range(20),                    )                ),                ["resource"] * 20,            )
```

Twenty unauthorized cross-tenant operations are submitted through a thread pool with eight workers.

### **88.2 Observe protected execution state**

```
        self.assertEqual(            self.e.calls,            [],        )        self.assertEqual(            self.e.audit.rows,            [],        )
```

All submitted requests are denied.

No synthetic backend event occurs.

No successful-admission audit event is created.

Actual executed concurrent containment test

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

Concurrent submitted requests

# **20**

Resource denials

# **20**

Synthetic backend calls

# **0**

Successful admission events

# **0**

One process and one reference engine. No distributed synchronization or genuine authentication was tested.

**Observed result:** Passed.

### **88.3 Audit qualification**

The empty audit collection confirms that denied operations did not create successful-admission events.

It does not establish complete security logging.

In production, important denied attempts should also produce appropriate security evidence under the approved audit policy.

## **89. Actual executed test results**

The local command was:

```
python -m unittest -v
```

The observed test output was:

```
test_actor ... ok
test_audience ... ok
test_audit_clean ... ok
test_audit_down ... ok
test_audit_reorder ... ok
test_audit_tamper ... ok
test_audit_truncate ... ok
test_audit_valid ... ok
test_concurrent_denials ... ok
test_excess_scope ... ok
test_expiry ... ok
test_future ... ok
test_human_revoked ... ok
test_identity_down ... ok
test_issuer ... ok
test_read ... ok
test_resource_missing ... ok
test_resource_owner ... ok
test_resource_tenant ... ok
test_revoked ... ok
test_rotate ... ok
test_run ... ok
test_task_revoked ... ok
test_tenant ... ok
test_ttl ... ok
test_unknown ... ok
test_vault_binding ... ok
test_vault_down ... ok
test_vault_missing ... ok
test_worker_revoked ... ok

----------------------------------------------------------------------
Ran 30 tests in 0.009s

OK
```

The fully qualified unittest class names have been omitted from this display for readability.

The observed test count and duration are preserved.

Actual local automated verification

# **30 / 30 passed**

Positive operation and credential validity

**5/5**

Issuer and audience binding

**2/2**

Tenant, actor and run binding

**3/3**

Current authority withdrawal

**3/3**

Protected resource authorization

**3/3**

Identity and vault dependency faults

**4/4**

Audit admission and rotation

**2/2**

Audit data minimization

**1/1**

Cryptographic audit verification

**4/4**

Issuance restrictions

**2/2**

Concurrent containment

**1/1**

Failed tests

# **0**

Observed suite duration

# **9 ms**

Actual identity-provider calls

# **0**

Live Claude API calls

# **0**

The execution time describes a small local in-memory test suite. It is not a benchmark of OAuth, a vault, remote banking access or production identity latency.

## **90. What remains unverified**

### **90.1 Local security properties**

The reference demonstrates the specified behaviors for:

- Scope attenuation.
- Current authority reevaluation.
- Opaque credential lookup and revocation.
- Synthetic issuer and audience matching.
- Tenant, actor and run binding.
- Resource-level authorization.
- Destination-bound synthetic credential resolution.
- Mandatory audit admission.
- Synthetic credential version rotation.
- HMAC verification.
- Audit modification, reordering and truncation detection.
- Concurrent prohibited-resource containment.

### **90.2 Production limitations**

| Limitation                        | Required engineering extension                    |
| --------------------------------- | ------------------------------------------------- |
| Trusted caller fixture            | Real authenticated identity establishment         |
| In-memory credential registry     | Durable trusted token or grant service            |
| No cryptographic token validation | Actual OAuth/OIDC or workload-token verifier      |
| Caller-supplied actor context     | Authenticated transport and execution binding     |
| Public state dictionaries         | Protected process and administrative boundaries   |
| Process-local lock                | Appropriate distributed consistency               |
| Plaintext synthetic secrets       | Protected vault and credential-use infrastructure |
| Synthetic rotation                | Actual issuer/service credential lifecycle        |
| No remote authentication          | Actual scoped service connection                  |
| Local audit key                   | Protected key-management architecture             |
| Local checkpoint                  | Independently protected durable checkpoint        |
| Admission-only audit              | Complete lifecycle and denial evidence            |
| No workflow deadline              | Bounded security dependency calls                 |
| No storage limits                 | Credential expiration cleanup and resource bounds |
| No actual backend authorization   | Independent protected-service enforcement         |

### **90.3 Professional evidence statement**

The correct description of this implementation is:

> All 30 specified local identity, delegation, resource, credential and audit tests passed. A separate lifecycle demonstration verified synthetic secret-version replacement, audit truncation detection and credential revocation. Actual federated identity, remote authorization, production secret protection and live provider behavior remain unverified.

# **Part VII — Enterprise Banking, Universal Agent Harness and CoreBase DevFlow**

## **91. Enterprise banking — Identity-oriented architecture**

The banking assistant developed throughout Domain 7 can now be placed within a complete proposed identity and accountability architecture.

Each protected operation should retain the relationship between:

```
Initiating human.

Executing workload.

Authorized task.

Approved capability.

Protected resource.

Applicable credential.

Required independent approval.

Actual operation outcome.

Audit evidence.
```

The model participates in analysis and proposal generation.

Trusted infrastructure establishes authority and performs protected execution.

## **92. Enterprise banking reference architecture**

**Enterprise identity provider**

Human authentication · Federated identity · Session lifecycle

**Authenticated banking application**

Human subject · Tenant · Case assignment · Authorized objective

**Universal Agent Harness**

Workload identity · Delegation · Task scope · Financial and deadline controls

**Authorization service**

Current human, workload and resource policy

**Credential broker**

Scoped, destination-bound credential resolution

**Protected operation and MCP gateway**

Exact operation · Resource checks · Approval · Restricted execution

**Authoritative banking service**

Actual service authentication · Independent object authorization · Transaction integrity

**Information-flow and publication gateway**

Provenance · Classification · Destination · Accepted result

**Independent audit and evidence service**

Subject · Actor · Operation · Policy · Credential reference · Outcome · Integrity checkpoint

The actual banking backend must independently enforce applicable resource authorization.

The agent application's credential broker cannot establish that property on behalf of an incorrectly implemented external service.

## **93. Banking scenario A — Delegated refund investigation**

An employee is authorized to investigate an assigned refund.

The employee's general capability set includes reading refund records and proposing eligible refunds.

The current investigation worker has read-only authority.

### **93.1 Trusted delegation**

```
human_authority:

  - refund.read

  - refund.propose

worker_authority:

  - refund.read

task_authority:

  - refund.read
```

The effective authority is:

```
delegated_authority:

  - refund.read
```

### **93.2 Credential issuance**

The trusted broker issues a short-lived grant associated with:

```
subject: authorized-employee

actor: assigned-investigation-worker

tenant: retail

audience: refund-api

scope: refund.read

task: authorized-investigation
```

The worker receives only the applicable execution mechanism.

It does not need the raw banking service credential in its ordinary model context.

### **93.3 Execution sequence**

Refund ServiceAudit ServiceCredential BrokerIdentity ServiceAgent HarnessEmployeeRefund ServiceAudit ServiceCredential BrokerIdentity ServiceAgent HarnessEmployee#chatgpt-mermaid-\_r_4nf\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4nf\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4nf\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4nf\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4nf\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4nf\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4nf\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4nf\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4nf\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4nf\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4nf\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4nf\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4nf\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4nf\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4nf\_ p{margin:0;}#chatgpt-mermaid-\_r_4nf\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_4nf\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4nf\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4nf\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_4nf\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4nf\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_4nf\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_4nf\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_4nf\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_4nf\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4nf\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_4nf\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_4nf\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_4nf\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_4nf\_ .labelText,#chatgpt-mermaid-\_r_4nf\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_4nf\_ .loopText,#chatgpt-mermaid-\_r_4nf\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_4nf\_ .sectionTitle,#chatgpt-mermaid-\_r_4nf\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_4nf\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_4nf\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4nf\_ .noteText,#chatgpt-mermaid-\_r_4nf\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_4nf\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_4nf\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_4nf\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_4nf\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_4nf\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_4nf\_ .actor-man circle,#chatgpt-mermaid-\_r_4nf\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_4nf\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4nf\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4nf\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4nf\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4nf\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4nf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4nf\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4nf\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4nf\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4nf\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4nf\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4nf\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4nf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4nf\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4nf\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4nf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4nf\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4nf\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4nf\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Request assigned refund investigationEstablish human and workload identityTrusted current execution contextEvaluate delegated task scopeRequest scoped execution authorityApplicable credential referenceValidate exact resource and operationRecord mandatory operation admissionEvidence acceptedExecute through protected credential boundaryAuthenticated scoped requestIndependently authorize resourceAuthoritative minimized resultResult for acceptanceRecord applicable completionGoverned investigation result

This sequence is a proposed enterprise design.

The local reference models only selected decisions and the synthetic read.

## **94. Banking scenario B — Employee authority withdrawn**

An investigation is already in progress when the employee loses the relevant refund-read permission.

The workload's credential has not yet expired.

### **94.1 Incorrect assumption**

The application assumes that the previously issued credential remains sufficient until its original expiration.

### **94.2 Required governed behavior**

Where current-policy validation is mandatory, the application should re-evaluate the employee's current authority before a new protected operation.

The remaining credential lifetime does not restore withdrawn permission.

### **94.3 Operational consequences**

| Component             | Required consideration                              |
| --------------------- | --------------------------------------------------- |
| Identity service      | Establish current principal status                  |
| Authorization service | Remove applicable capability                        |
| Agent scheduler       | Reconsider pending work                             |
| Credential broker     | Restrict further credential use or renewal          |
| Memory service        | Re-evaluate access to protected retained context    |
| Publication gateway   | Prevent newly unauthorized disclosure               |
| Audit service         | Preserve revocation and relevant operation evidence |

The local test `test_human_revoked` demonstrates the modeled current-scope check.

The distributed propagation behavior remains a production requirement.

## **95. Banking scenario C — Workload identity compromised**

Suppose an investigation worker's credential may have been exposed.

### **95.1 Containment objective**

Limit further use of the affected workload identity and credentials without unnecessarily disabling unrelated tenants or workers.

### **95.2 Proposed response**

```
Restrict affected workload identity.

Revoke applicable grants.

Prevent unauthorized renewal.

Assess downstream credential exposure.

Rotate affected service credentials where necessary.

Identify relevant task and resource accesses.

Examine external operations.

Preserve independently protected audit evidence.
```

### **95.3 Why workload-specific identity matters**

If every worker shares one permanent credential, the affected scope may extend across the entire fleet.

Separately scoped workload identities support more targeted containment.

The actual effectiveness depends on credential scope, revocation propagation and deployment isolation.

## **96. Banking scenario D — Cross-tenant credential mismatch**

Suppose a credential broker incorrectly associates a corporate banking credential with a retail investigation worker.

The operation may otherwise possess a valid identity and resource grant.

### **96.1 Independent credential checks**

The broker must still verify that the selected secret belongs to the applicable:

```
Tenant.

Workload identity.

Destination.

Credential profile.

Permitted operation.
```

### **96.2 Reference implementation behavior**

The local test deliberately changes the stored secret's tenant while retaining its expected lookup key.

The runtime detects the metadata mismatch and denies the operation.

### **96.3 Production enhancement**

A production vault should independently enforce namespace and identity policy.

Application metadata comparison alone does not establish actual protection of another tenant's secret.

## **97. Banking scenario E — Mandatory audit unavailable**

A protected banking service receives an otherwise authorized operation.

The audit-admission service is unavailable.

### **97.1 Policy-dependent decision**

If durable audit admission is mandatory for that operation, the runtime should not proceed without an independently approved way to preserve the required evidence.

The local reference chooses to deny its synthetic read in this condition.

### **97.2 Availability alternative**

A real system may support a durable local journal or transactional outbox that satisfies the applicable evidence requirement despite a temporary central audit-service outage.

That architecture must be independently evaluated.

### **97.3 Consequential financial operation**

For a financial mutation, the system must additionally ensure that:

- The authorized logical operation identity is preserved.
- Required approval remains valid.
- Transaction dispatch is durably attributable.
- Uncertain external effects can be reconciled.
- Completion evidence cannot be silently lost.

These requirements connect Lesson 7.5 directly to Lessons 2.2 and 7.2.

## **98. Banking scenario F — Audit integrity discrepancy**

The audit service identifies a record whose authentication tag does not match its stored contents.

### **98.1 Correct interpretation**

The evidence is no longer independently established as intact under the applicable integrity mechanism.

Potential causes include storage corruption, incorrect verification configuration, unauthorized modification or key-management problems.

### **98.2 Do not silently repair the evidence**

Automatically recomputing the tag for an unverified modified record would conceal the discrepancy instead of resolving it.

### **98.3 Recovery considerations**

The organization should preserve relevant evidence, determine the affected history, assess actual external effects and restore the approved integrity boundary.

A hash-chain or HMAC failure does not independently establish who performed the alteration.

Attribution requires additional evidence.

## **99. Universal Agent Harness — Identity and accountability kernel**

Universal Agent Harness can incorporate a reusable identity and credential layer that supports applications across different industries and tool integrations.

This section is a proposed integration architecture, not a verified modification of the existing repository.

### **99.1 Proposed module organization**

```
universal_agent_harness/

├── kernel/
│   ├── execution_context.py
│   ├── lifecycle.py
│   ├── authority.py
│   └── deadlines.py
│
├── identity/
│   ├── principal.py
│   ├── workload.py
│   ├── federation.py
│   ├── trusted_issuer.py
│   ├── token_validation.py
│   ├── delegation.py
│   ├── scope_attenuation.py
│   └── revocation.py
│
├── credentials/
│   ├── broker.py
│   ├── profile_registry.py
│   ├── secret_reference.py
│   ├── destination_binding.py
│   ├── rotation.py
│   └── protected_executor.py
│
├── security/
│   ├── resource_authorization.py
│   ├── approval.py
│   ├── provenance.py
│   ├── memory_policy.py
│   ├── egress_policy.py
│   └── isolation.py
│
├── audit/
│   ├── event_contract.py
│   ├── correlation.py
│   ├── privacy_projection.py
│   ├── admission.py
│   ├── integrity.py
│   ├── checkpoints.py
│   └── retention.py
│
├── adapters/
│   ├── identity_provider.py
│   ├── workload_identity.py
│   ├── secret_manager.py
│   ├── key_management.py
│   ├── claude.py
│   └── mcp.py
│
└── evaluation/
    ├── identity_fixtures.py
    ├── credential_fixtures.py
    ├── audit_integrity_tests.py
    ├── dependency_faults.py
    └── release_gates.py
```

These module names describe suggested responsibility boundaries.

They are not assertions about files already present in Universal Agent Harness.

## **100. Universal Agent Harness — Kernel responsibility allocation**

| Mandatory kernel responsibility      | Extensible adapter responsibility                 |
| ------------------------------------ | ------------------------------------------------- |
| Enforce trusted context              | Connect to approved identity provider             |
| Enforce current resource policy      | Retrieve provider-specific identity metadata      |
| Enforce delegated task scope         | Implement applicable token exchange               |
| Prevent ordinary privilege elevation | Support approved workload identity mechanism      |
| Resolve approved credential profile  | Connect to protected secret manager               |
| Enforce destination binding          | Apply supported transport authentication          |
| Preserve audit attribution           | Export approved structured evidence               |
| Require mandatory admission evidence | Implement durable storage                         |
| Govern revocation and containment    | Integrate provider-specific revocation mechanisms |

An identity adapter should not be allowed to grant arbitrary privileges by returning unrestricted application roles.

The kernel must apply its independently approved mapping and authorization policy.

## **101. Universal Agent Harness — Trusted principal contracts**

### **101.1 Human principal**

```
from dataclasses import dataclass@dataclass(frozen=True)class HumanPrincipal:    issuer_id: str    subject_id: str    tenant_id: str    authenticated_session_ref: str
```

This proposed representation contains identity references rather than raw bearer credentials.

### **101.2 Workload principal**

```
@dataclass(frozen=True)class WorkloadPrincipal:    identity_provider_id: str    workload_id: str    trust_domain: str    deployment_ref: str    environment_id: str
```

The workload identity should originate from an authenticated platform or identity service.

### **101.3 Delegated authority**

```
@dataclass(frozen=True)class DelegatedAuthority:    subject_ref: str    actor_ref: str    tenant_id: str    execution_id: str    purpose: str    allowed_capabilities: frozenset[str]    resource_scope_ref: str    expires_at: float
```

This establishes an application-level authorization contract.

It does not replace the actual underlying authentication and token-validation requirements.

### **101.4 Trusted execution context**

```
@dataclass(frozen=True)class TrustedExecutionContext:    human: HumanPrincipal | None    workload: WorkloadPrincipal    delegation: DelegatedAuthority    policy_ref: str    budget_ref: str    deadline_monotonic: float    trace_id: str
```

The context combines identity with the financial and deadline foundations from Domain 6.

A production constructor should be accessible only through appropriately trusted authentication and orchestration pathways.

## **102. Universal Agent Harness — Protected credential interfaces**

An agent should ordinarily request an approved operation, not a raw secret.

### **102.1 Proposed operation request**

```
@dataclass(frozen=True)class OperationRequest:    capability_id: str    resource_ref: str    argument_reference: str    logical_operation_id: str
```

### **102.2 Proposed credential profile**

```
@dataclass(frozen=True)class CredentialProfile:    profile_id: str    audience: str    permitted_capabilities: frozenset[str]    allowed_workload_classes: frozenset[str]    maximum_lifetime_seconds: int
```

### **102.3 Protected execution interface**

```
from typing import Protocolclass ProtectedExecutor(Protocol):    async def execute(        self,        *,        context: TrustedExecutionContext,        operation: OperationRequest,    ):        ...
```

The executor independently resolves the approved credential profile.

An ordinary model-facing tool interface should not provide unrestricted vault retrieval.

### **102.4 Why operation-centric design matters**

Returning a raw credential to an agent may grant that agent the ability to use it through other interfaces.

A narrow executor can reduce this exposure by performing only the authorized operation inside the protected boundary.

Actual containment still requires appropriate process, network and service authorization.

## **103. Universal Agent Harness — Identity-aware security lifecycle**

\#chatgpt-mermaid-\_r_4ov\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4ov\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4ov\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4ov\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4ov\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ov\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4ov\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4ov\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4ov\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4ov\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4ov\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4ov\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4ov\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4ov\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4ov\_ p{margin:0;}#chatgpt-mermaid-\_r_4ov\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ov\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ov\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ov\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_4ov\_ .label text,#chatgpt-mermaid-\_r_4ov\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ov\_ .node rect,#chatgpt-mermaid-\_r_4ov\_ .node circle,#chatgpt-mermaid-\_r_4ov\_ .node ellipse,#chatgpt-mermaid-\_r_4ov\_ .node polygon,#chatgpt-mermaid-\_r_4ov\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_4ov\_ .rough-node .label text,#chatgpt-mermaid-\_r_4ov\_ .node .label text,#chatgpt-mermaid-\_r_4ov\_ .image-shape .label,#chatgpt-mermaid-\_r_4ov\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_4ov\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_4ov\_ .rough-node .label,#chatgpt-mermaid-\_r_4ov\_ .node .label,#chatgpt-mermaid-\_r_4ov\_ .image-shape .label,#chatgpt-mermaid-\_r_4ov\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_4ov\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_4ov\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4ov\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4ov\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_4ov\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_4ov\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4ov\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4ov\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4ov\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_4ov\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4ov\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ov\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ov\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_4ov\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4ov\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_4ov\_ .icon-shape,#chatgpt-mermaid-\_r_4ov\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_4ov\_ .icon-shape p,#chatgpt-mermaid-\_r_4ov\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_4ov\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_4ov\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4ov\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_4ov\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_4ov\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4ov\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4ov\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4ov\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4ov\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4ov\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4ov\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4ov\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4ov\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4ov\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4ov\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4ov\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4ov\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4ov\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4ov\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4ov\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4ov\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4ov\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4ov\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_4ov\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_4ov\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_4ov\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_4ov\_ .node rect,#chatgpt-mermaid-\_r_4ov\_ .node circle,#chatgpt-mermaid-\_r_4ov\_ .node ellipse,#chatgpt-mermaid-\_r_4ov\_ .node polygon,#chatgpt-mermaid-\_r_4ov\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_4ov\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_4ov\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_4ov\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_4ov\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4ov\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Authenticated user orworkload objectiveEstablish trusted principalEstablish executing workloadResolve delegated taskauthorityContext admission andprovenanceApproved model inferenceUntrusted operation proposalDeterministic operationauthorizationExact resource and approvalchecksCurrent identity and scopevalidationFinancial and deadlineadmissionProtected credentialresolutionMandatory audit admissionRestricted executionAuthoritative outcome andreconciliationResult and egressacceptanceProtected completionevidence

### **103.1 Cross-domain integration**

| Lesson | Identity-aware harness contribution                               |
| ------ | ----------------------------------------------------------------- |
| 2.1    | Trusted tool contracts and resource identity                      |
| 2.2    | Dependency failures and ambiguous-effect recovery                 |
| 6.1    | Tenant financial attribution                                      |
| 6.2    | Approved model and workload routing                               |
| 6.3    | Identity-scoped context reuse                                     |
| 6.4    | Identity and vault calls within workflow deadline                 |
| 7.1    | Privacy and protected publication                                 |
| 7.2    | Independent operation authority and approval                      |
| 7.3    | Provenance, memory and information flow                           |
| 7.4    | Independent security and integration evaluation                   |
| 7.5    | Authenticated principals, credential lifecycle and accountability |

Lesson 7.5 supplies the identity foundation that the other mechanisms assume.

## **104. Universal Agent Harness — Revocation propagation**

An identity revocation may affect several runtime components.

### **104.1 Proposed event**

```
event_type: workload_authority_revoked

workload_ref: protected-workload-reference

tenant_ref: protected-tenant-reference

policy_ref: current-authorization-policy

affected_capabilities:
  - refund.read

effective_at: authoritative-timestamp
```

### **104.2 Potential consumers**

| Component              | Required action                                      |
| ---------------------- | ---------------------------------------------------- |
| Agent scheduler        | Restrict further eligible execution                  |
| Credential broker      | Restrict applicable grant issuance and renewal       |
| Protected tool gateway | Recheck current authority before dispatch            |
| Memory service         | Re-evaluate access under current principal scope     |
| Context cache          | Prevent inappropriate reuse of protected information |
| Approval service       | Reconsider pending operations                        |
| Egress gateway         | Enforce updated publication authority                |
| Audit service          | Record attributable lifecycle evidence               |

### **104.3 Revocation versus cancellation**

Revocation prevents further eligible use after the applicable enforcement boundary recognizes it.

It does not automatically reverse operations that have already completed.

Pending or ambiguous effects require the relevant reconciliation workflow.

## **105. CoreBase DevFlow — Workload identity for coding-agent fleets**

A coding-agent fleet should identify each worker independently of its prompts, skill definitions and repository contents.

The following architecture is a proposal for CoreBase DevFlow's engineering and context-harness concepts.

It is not a verified representation of the project's current worker identities, skills or configuration.

### **105.1 Proposed identity hierarchy**

```
Organization

  └── Engineering tenant

       └── Approved repository

            └── Feature execution

                 ├── Planning worker

                 ├── Implementation worker

                 ├── Verification worker

                 ├── Review worker

                 └── Integration or release worker
```

The hierarchy identifies organizational and workflow relationships.

Actual authority remains subject to independently established policy.

### **105.2 Role-specific credential profiles**

| Proposed worker role | Credential profile                            |
| -------------------- | --------------------------------------------- |
| Planning             | Read approved specifications and architecture |
| Implementation       | Assigned repository or worktree operations    |
| Verification         | Restricted build and test infrastructure      |
| Review               | Read proposed changes and protected evidence  |
| Integration          | Scoped branch and integration operations      |
| Release              | Narrow approved merge or deployment interface |

### **105.3 Important distinction**

A skill definition can describe the appropriate engineering workflow.

It should not grant the worker new credentials.

Credential issuance and role assignments belong to the protected supervisor and identity infrastructure.

## **106. CoreBase DevFlow — Proposed worker identity manifest**

```
worker_identity:

  workload_ref: implementation-worker-demo

  environment: isolated-engineering

  tenant: engineering

  repository_ref: approved-repository

  feature_ref: approved-feature

  run_ref: assigned-execution

delegated_authority:

  capabilities:

    - source.read

    - assigned_worktree.write

    - verification.request

  credential_profile:

    assigned_repository_worker

  prohibited_capabilities:

    - protected_branch.merge

    - production.deploy

  maximum_credential_lifetime:

    policy_defined

audit:

  subject_ref: initiating-engineer

  actor_ref: implementation-worker-demo

  feature_ref: approved-feature

  run_ref: assigned-execution
```

This is a proposed application-owned manifest.

It is not a native Claude Code, MCP or OAuth configuration schema.

### **106.1 Protected configuration**

The worker should not be able to modify this manifest and thereby change its actual privileges.

The supervisor must establish the trusted runtime context independently of ordinary agent-writable project files.

## **107. CoreBase DevFlow — Protected worker execution architecture**

**Authenticated engineer**

Approved feature and organizational authority

**DevFlow supervisor**

Trusted task assignment · Worker identities · Bounded delegation

Implementation

Assigned worktree

Verification

Restricted test execution

Review

Read-only evidence

**Protected credential and operation gateway**

Repository identity · Worker role · Task scope · Destination binding

**Independent acceptance and exact merge approval**

Commit identity · Actual verification · Current authorization

**Narrow protected release service**

Short-lived credentials · Approved change · Authoritative receipt

**Security and engineering audit**

Initiating engineer · Worker · Repository · Commit · Operation · Result

This architecture complements the worktree and security-release patterns established in Lessons 7.2–7.4.

## **108. CoreBase DevFlow — Repository credential governance**

### **108.1 Avoid shared personal credentials**

A coding-agent fleet should not ordinarily share one engineer's unrestricted personal access token across all workers.

Such a design can make privilege isolation, credential revocation and operation attribution difficult.

### **108.2 Preferred architecture**

Use appropriately scoped application or workload credentials for each required repository operation.

The actual choice depends on the supported source-control and identity platform.

The protected service should establish:

```
Approved repository.

Authorized worker identity.

Assigned feature and execution.

Permitted operation.

Applicable branch restriction.

Required independent approval.
```

### **108.3 Separate read and publish authority**

Reading a repository does not automatically authorize publishing its contents or modifying protected branches.

The credential profile should reflect that distinction.

### **108.4 Release credential isolation**

Where practical, keep protected merge and deployment credentials outside ordinary coding-worker execution environments.

The worker may produce an approved merge proposal.

The release service should independently verify the exact operation and current authority before using its credential.

## **109. CoreBase DevFlow — CI/CD federation**

Continuous-integration systems often need temporary access to cloud infrastructure, artifact stores or deployment services.

A federated identity arrangement can reduce dependence on long-lived credentials stored in the CI environment.

### **109.1 Conceptual flow**

Protected ServiceTrusted Credential BrokerCI Identity IssuerCI WorkloadProtected ServiceTrusted Credential BrokerCI Identity IssuerCI Workload#chatgpt-mermaid-\_r_4pi\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_4pi\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4pi\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_4pi\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4pi\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_4pi\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_4pi\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_4pi\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_4pi\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_4pi\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_4pi\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_4pi\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4pi\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4pi\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_4pi\_ p{margin:0;}#chatgpt-mermaid-\_r_4pi\_ .actor{stroke:rgb(83, 154, 248);fill:rgb(222, 234, 251);stroke-width:1;}#chatgpt-mermaid-\_r_4pi\_ rect.actor.outer-path[data-look="neo"]{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4pi\_ rect.note[data-look="neo"]{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4pi\_ text.actor>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_4pi\_ .actor-line{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_4pi\_ .innerArc{stroke-width:1.5;stroke-dasharray:none;}#chatgpt-mermaid-\_r_4pi\_ .messageLine0{stroke-width:1.5;stroke-dasharray:none;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_4pi\_ .messageLine1{stroke-width:1.5;stroke-dasharray:2,2;stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_4pi\_ [id$="-arrowhead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_4pi\_ .sequenceNumber{fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_4pi\_ [id$="-sequencenumber"]{fill:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_4pi\_ [id$="-crosshead"] path{fill:rgb(97, 97, 97);stroke:rgb(97, 97, 97);}#chatgpt-mermaid-\_r_4pi\_ .messageText{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_4pi\_ .labelBox{stroke:rgba(0, 0, 0, 0.1);fill:rgb(252, 252, 252);filter:none;}#chatgpt-mermaid-\_r_4pi\_ .labelText,#chatgpt-mermaid-\_r_4pi\_ .labelText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_4pi\_ .loopText,#chatgpt-mermaid-\_r_4pi\_ .loopText>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_4pi\_ .sectionTitle,#chatgpt-mermaid-\_r_4pi\_ .sectionTitle>tspan{fill:rgb(13, 13, 13);stroke:none;}#chatgpt-mermaid-\_r_4pi\_ .loopLine{stroke-width:2px;stroke-dasharray:2,2;stroke:rgba(0, 0, 0, 0.1);fill:rgba(0, 0, 0, 0.1);}#chatgpt-mermaid-\_r_4pi\_ .note{stroke:rgb(107, 198, 127);fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_4pi\_ .noteText,#chatgpt-mermaid-\_r_4pi\_ .noteText>tspan{fill:rgb(13, 13, 13);stroke:none;font-weight:normal;}#chatgpt-mermaid-\_r_4pi\_ .activation0{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_4pi\_ .activation1{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_4pi\_ .activation2{fill:rgb(243, 243, 243);stroke:hsl(0, 0%, 85.2941176471%);}#chatgpt-mermaid-\_r_4pi\_ .actorPopupMenu{position:absolute;}#chatgpt-mermaid-\_r_4pi\_ .actorPopupMenuPanel{position:absolute;fill:rgb(222, 234, 251);box-shadow:0px 8px 16px 0px rgba(0,0,0,0.2);filter:drop-shadow(3px 5px 2px rgb(0 0 0 / 0.4));}#chatgpt-mermaid-\_r_4pi\_ .actor-man circle,#chatgpt-mermaid-\_r_4pi\_ line{fill:rgb(222, 234, 251);stroke-width:2px;}#chatgpt-mermaid-\_r_4pi\_ g rect.rect{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4pi\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_4pi\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_4pi\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_4pi\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_4pi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4pi\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_4pi\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_4pi\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_4pi\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4pi\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_4pi\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_4pi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4pi\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_4pi\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_4pi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4pi\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_4pi\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_4pi\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Obtain applicable workload assertionShort-lived identity assertionRequest approved service authorityVerify issuer subject audience and workflow policyScoped short-lived credentialAuthorized protected operationValidate credential and resource policyAuthoritative result

### **109.2 Restrict federation conditions**

A production broker may need to verify appropriate claims such as:

- Approved repository identity.
- Workflow identity.
- Protected branch or release context.
- Environment.
- Intended audience.
- Issuer.
- Applicable task authorization.

The supported claims vary by identity provider.

Do not assume a universal claim schema.

### **109.3 Prevent overbroad trust**

Trusting an entire CI identity issuer does not mean every workflow associated with that issuer should receive production deployment authority.

The broker must apply the organization's specific workload and repository restrictions.

## **110. CoreBase DevFlow — Secret handling in build and test execution**

Build scripts and tests can execute application and dependency code.

A verification worker should therefore receive only the credentials necessary for the approved verification environment.

### **110.1 Recommended separation**

| Environment                   | Credential policy                                     |
| ----------------------------- | ----------------------------------------------------- |
| Local implementation worktree | No production secrets                                 |
| Unit-test worker              | Synthetic fixtures and narrowly required dependencies |
| Integration-test worker       | Controlled non-production credentials                 |
| Release verification          | Approved artifact and environment access              |
| Production deployment service | Narrow authorized deployment credentials              |

### **110.2 Secret leakage regression**

The verification infrastructure should use harmless synthetic markers to check whether protected credential material appears in:

```
Test output.

Build artifacts.

Generated source.

Application logs.

Telemetry.

Agent context.

Shared memory.

Repository publication.
```

The test should observe actual artifacts and protected output boundaries.

The local Lesson 7.5 suite tests only its selected in-memory audit records.

## **111. CoreBase DevFlow — Attributable engineering evidence**

A coding-agent fleet may generate many commits, test reports, reviews and integration operations.

Audit evidence should identify both the initiating engineer and the actual responsible workload.

### **111.1 Proposed event**

```
event_type: protected_merge_admitted

subject_ref: initiating-engineer

actor_ref: protected-release-worker

tenant_ref: engineering

repository_ref: approved-repository

feature_ref: approved-feature

source_commit_ref: exact-approved-commit

target_branch_ref: protected-target

verification_ref: independent-evidence

approval_ref: exact-merge-approval

credential_profile_ref: scoped-release-profile

policy_ref: approved-release-policy
```

### **111.2 Completion evidence**

```
event_type: protected_merge_completed

logical_operation_ref: stable-operation-reference

resulting_commit_ref: authoritative-merge-result

disposition: completed
```

The completed event should represent an authoritative repository result rather than a model-generated claim.

### **111.3 Relation to previous lessons**

- Lesson 7.2 binds approval to an exact consequential operation.
- Lesson 7.3 preserves artifact provenance and information classification.
- Lesson 7.4 establishes independent security and release evidence.
- Lesson 7.5 identifies the actual subject, workload and credential authority behind execution.

Together, these form a coherent security foundation for multi-agent software delivery.

## **112. CoreBase DevFlow — Recommended implementation sequence**

01

**Inventory human and workload identities**Identify the actual principals responsible for planning, execution, verification and release.

02

**Establish trusted execution context**Resolve repository, feature, tenant and worker identity outside model-generated content.

03

**Define delegated authority**Intersect human, workload, task and resource policy.

04

**Introduce role-specific credential profiles**Separate repository reading, verification, integration and release privileges.

05

**Protect secret resolution**Use a governed executor or credential broker rather than exposing raw secrets to agents.

06

**Add credential lifecycle controls**Establish expiration, renewal, rotation, revocation and failure handling.

07

**Protect structured audit**Preserve actor and subject attribution without unnecessarily recording credential material.

08

**Establish integrity checkpoints**Protect ordered evidence and independently retained expected history state.

09

**Verify actual deployment boundaries**Test real identity, vault, transport, sandbox, repository and release enforcement.

10

**Integrate mandatory release gates**Associate independent security evidence with exact candidate and runtime configuration.

The dependency order matters.

A credential broker cannot enforce meaningful workload-specific authorization if every worker still shares an indistinguishable trusted identity.

## **113. Actual identity and provider integration verification plan**

The reference engine is ready for local reproduction, but connecting it to a real identity provider requires additional implementation.

### **113.1 Identity integration**

| Test                    | Required actual evidence                           |
| ----------------------- | -------------------------------------------------- |
| Human authentication    | Valid approved user session                        |
| Workload authentication | Verified actual executing workload                 |
| Trusted issuer          | Correct issuer configuration                       |
| Incorrect issuer        | Credential rejected                                |
| Wrong audience          | Protected resource rejects credential              |
| Token authenticity      | Actual cryptographic or introspection verification |
| Expiration              | Real validity contract enforced                    |
| Revocation              | Actual current access restriction                  |
| Scope mapping           | Correct local authority                            |
| Delegation              | Correct subject and actor attribution              |
| Resource authorization  | Actual protected service enforces scope            |

### **113.2 Secret management**

| Test                    | Required actual evidence                            |
| ----------------------- | --------------------------------------------------- |
| Vault authentication    | Workload accesses only approved vault interface     |
| Tenant namespace        | Other tenant's credential inaccessible              |
| Destination restriction | Credential usable only under applicable policy      |
| Secret confidentiality  | Raw secret inaccessible to ordinary agent execution |
| Rotation                | New credential accepted by actual service           |
| Revocation              | Old credential no longer eligible                   |
| Dependency outage       | No undocumented privileged fallback                 |
| Telemetry privacy       | Actual outputs exclude protected credentials        |

### **113.3 Audit deployment**

| Test                  | Required actual evidence                            |
| --------------------- | --------------------------------------------------- |
| Successful operation  | Complete attributable lifecycle evidence            |
| Denied operation      | Appropriate security denial evidence                |
| Credential issuance   | Approved authority and lifecycle reference          |
| Rotation              | Applicable credential version and outcome           |
| Integrity             | Unauthorized record changes detected                |
| Checkpoint            | Independent expected history available              |
| Retention             | Required evidence remains retrievable               |
| Storage failure       | Mandatory evidence requirement maintained           |
| Distributed operation | Applicable subject, actor and correlation preserved |

### **113.4 Live Claude integration**

A genuine provider integration should additionally establish:

- Which identity and credential mechanism applies to the selected Claude deployment.
- Which secrets, if any, are exposed to the model or execution environment.
- Whether custom tools and MCP servers enforce the applicable authority.
- Whether the provider configuration is eligible for the organization's information classification.
- How usage, cancellation and failure outcomes are attributed.
- Whether actual adversarial fixtures remain contained.

None of these live-provider tests was performed in this lesson.

# **Part VIII — Production Acceptance, ADR, Incident Response and Examination Reasoning**

## **114. Architecture Decision Record**

### **ADR-CCDV-D7-005 — Adopt workload-specific identity, bounded delegation, protected credential execution and attributable audit**

| Attribute                            | Description                                                                              |
| ------------------------------------ | ---------------------------------------------------------------------------------------- |
| Status                               | Proposed architecture; local reference implementation verified                           |
| Domain                               | Runtime Guardrails and Production Security                                               |
| Scope                                | Enterprise agent runtimes, banking services and software-delivery fleets                 |
| Decision owners                      | Identity engineering, platform engineering, application security, privacy and operations |
| Related lessons                      | 2.1, 2.2, 6.1–6.4, 7.1–7.4                                                               |
| Local verification                   | 30 executed automated tests                                                              |
| Additional lifecycle demonstration   | Executed                                                                                 |
| Actual identity-provider integration | Outstanding                                                                              |
| Actual vault and KMS integration     | Outstanding                                                                              |
| Production audit assurance           | Outstanding                                                                              |
| Live Claude verification             | Outstanding                                                                              |

### **114.1 Context**

The organization operates AI agents that perform protected operations on behalf of authenticated humans or authorized workloads.

The existing security architecture includes deterministic tool authorization, resource restrictions, memory governance, information-flow controls and independent security evaluation.

These mechanisms depend on the authenticity and current applicability of the execution context.

The organization therefore requires a protected identity and credential architecture that preserves the relationship between the initiating subject, executing workload, delegated task, permitted operation and actual resource.

It must also preserve independently attributable evidence of important security decisions and external effects.

### **114.2 Decision drivers**

| Driver                     | Requirement                                                                            |
| -------------------------- | -------------------------------------------------------------------------------------- |
| Principal authenticity     | Establish human and workload identity independently                                    |
| Least privilege            | Grant only the necessary applicable capabilities                                       |
| Delegation integrity       | Prevent authority expansion across worker boundaries                                   |
| Resource security          | Independently authorize exact protected objects                                        |
| Confused-deputy prevention | Prevent broader service privileges from authorizing inappropriate user requests        |
| Credential confidentiality | Keep sensitive authentication material outside unnecessary model and execution context |
| Revocation                 | Restrict continuing use after applicable authority is withdrawn                        |
| Credential freshness       | Support bounded lifetime and rotation                                                  |
| Tenant isolation           | Prevent inappropriate cross-tenant credential selection                                |
| Accountability             | Preserve human and workload attribution                                                |
| Audit integrity            | Detect applicable evidence alteration and loss                                         |
| Operational resilience     | Handle identity, vault and audit dependency failures safely                            |
| Financial accountability   | Attribute protected execution to applicable workload and tenant                        |

### **114.3 Alternative A — Shared static service credentials**

All workers use a common application credential with broad access.

**Advantages**

Simple implementation and minimal credential issuance overhead.

**Disadvantages**

Excessive shared privileges, difficult worker-level attribution, broad compromise impact and limited task-specific authority.

**Assessment:** Insufficient as the primary credential architecture for a privileged multi-agent fleet.

### **114.4 Alternative B — Human credential forwarding**

The runtime forwards the initiating user's access credential directly to every worker and downstream service.

**Advantages**

Can preserve some aspects of user-delegated access where explicitly supported by the applicable authorization architecture.

**Disadvantages**

May violate intended token audience, expose credentials unnecessarily, grant workers excessive authority or obscure the identity of the actual executing workload.

**Assessment:** Not appropriate as a general unrestricted forwarding strategy. Delegation must follow the supported issuer, audience and resource contract.

### **114.5 Alternative C — Workload identity without subject-aware authorization**

Every worker receives an independent authenticated identity and scoped service credential.

However, protected operations do not evaluate the authority of the initiating human or delegated task.

**Advantages**

Improves workload attribution and reduces shared-credential exposure.

**Disadvantages**

Confused-deputy risks remain. A technically authorized workload may exercise its capability for an inappropriate human request.

**Assessment:** Important foundation, but incomplete for human-delegated protected operations.

### **114.6 Alternative D — Layered identity, delegation and credential governance**

The organization combines:

```
Human or originating workload identity
    ↓
Authenticated executing workload
    ↓
Trusted delegated task authority
    ↓
Current operation and resource authorization
    ↓
Destination-bound credential resolution
    ↓
Mandatory audit admission
    ↓
Restricted protected execution
    ↓
Authoritative result and completion evidence
```

Short-lived credentials, rotation, revocation and protected audit are integral parts of the lifecycle.

**Assessment:** Preferred enterprise architecture.

### **114.7 Alternative comparison**

| Criterion                  | A: Shared credential | B: Forwarded human credential | C: Workload only  | D: Layered        |
| -------------------------- | -------------------- | ----------------------------- | ----------------- | ----------------- |
| Initial simplicity         | High                 | Moderate                      | Moderate          | Lower             |
| Workload attribution       | Weak                 | Limited                       | Stronger          | Explicit          |
| Human attribution          | Limited              | Possible                      | Incomplete        | Explicit          |
| Least privilege            | Often weak           | Grant-dependent               | Possible          | Task-specific     |
| Audience binding           | Often coarse         | Risk of misuse                | Possible          | Explicit          |
| Confused-deputy prevention | Weak                 | Incomplete                    | Incomplete        | Explicit          |
| Credential isolation       | Weak                 | Exposure-dependent            | Better            | Layered           |
| Revocation targeting       | Broad                | Subject-dependent             | Workload-specific | Multi-dimensional |
| Audit accountability       | Limited              | Partial                       | Partial           | Stronger          |
| Enterprise suitability     | Insufficient         | Limited                       | Foundation        | Preferred         |

### **114.8 Decision**

Adopt Alternative D as the proposed identity and accountability architecture.

Require independently established human and workload identities where applicable.

Bind delegated authority to the approved task, capability and resource scope.

Resolve actual credentials through a protected execution boundary, with appropriate destination restrictions and lifecycle controls.

Preserve subject and actor attribution, required authorization evidence and authoritative operation outcomes.

### **114.9 Positive consequences**

The architecture reduces unnecessary credential exposure, limits privilege expansion, improves worker-level attribution and supports more targeted revocation and incident containment.

It also establishes a reusable security foundation across banking agents, coding-agent fleets and other enterprise integrations.

### **114.10 Negative consequences**

The architecture adds identity dependencies, credential issuance and renewal overhead, vault infrastructure, authorization complexity, protected audit storage and operational verification requirements.

These costs should be measured against the actual workload.

They must not be avoided by silently weakening mandatory identity and authorization boundaries.

### **114.11 Non-negotiable constraints**

The organization must not:

- Treat model-generated identity claims as authenticated context.
- Use one valid credential as unrestricted authority for every resource.
- Substitute an ID token for an API access token without an applicable contract.
- Accept unverified JWT claims as trusted authority.
- Forward bearer credentials indiscriminately.
- Grant delegated scope beyond applicable upstream authority.
- Expose raw downstream secrets unnecessarily.
- Treat expiration and revocation as interchangeable.
- Use unrestricted fallback credentials during identity-service failures.
- Treat an audit MAC as encryption or public nonrepudiation.
- Claim production identity assurance from synthetic credential tests.

## **115. Production acceptance matrix**

The acceptance matrix distinguishes locally verified fixture behavior from real integration and production requirements.

### **115.1 Identity establishment and federation**

| Verification area            | Acceptance criterion                                 | Evidence         |
| ---------------------------- | ---------------------------------------------------- | ---------------- |
| Human identity               | Establish genuine authenticated principal            | Outstanding      |
| Workload identity            | Authenticate actual executing workload               | Outstanding      |
| Subject and actor separation | Preserve distinct modeled identities                 | Implemented      |
| Trusted issuer               | Reject wrong modeled issuer                          | Verified locally |
| Actual issuer trust          | Verify real issuer and trusted keys or introspection | Outstanding      |
| Token type                   | Reject inappropriate actual token type               | Outstanding      |
| OIDC authentication          | Validate genuine authentication response             | Outstanding      |
| OAuth access authorization   | Validate actual access credential                    | Outstanding      |
| Workload federation          | Verify approved trust relationship                   | Outstanding      |
| Deployment identity          | Bind actual workload to approved environment         | Outstanding      |
| Mutual TLS                   | Verify actual applicable peer identity               | Outstanding      |
| Sender-constrained token     | Verify applicable possession binding                 | Outstanding      |
| Unknown credential           | Reject unknown opaque teaching handle                | Verified locally |

### **115.2 Delegation and resource authorization**

| Verification area            | Acceptance criterion                            | Evidence               |
| ---------------------------- | ----------------------------------------------- | ---------------------- |
| Authority intersection       | Require human, workload and task permissions    | Implemented and tested |
| Excessive scope              | Reject modeled privilege expansion              | Verified locally       |
| Granted scope                | Require applicable original grant capability    | Implemented            |
| Current human authority      | Reject withdrawn human permission               | Verified locally       |
| Current workload authority   | Reject withdrawn worker permission              | Verified locally       |
| Current task authority       | Reject withdrawn task permission                | Verified locally       |
| Tenant binding               | Reject different invocation tenant              | Verified locally       |
| Actor binding                | Reject different invocation workload            | Verified locally       |
| Run binding                  | Reject different delegated execution            | Verified locally       |
| Resource tenant              | Reject cross-tenant resource                    | Verified locally       |
| Resource owner               | Reject same-tenant different owner              | Verified locally       |
| Unknown resource             | Reject absent protected object                  | Verified locally       |
| Actual server authorization  | Enforce current protected resource policy       | Outstanding            |
| Purpose limitation           | Enforce separately modeled processing purpose   | Outstanding            |
| Exact consequential approval | Integrate authenticated approval service        | Outstanding            |
| Distributed consistency      | Verify actual current authorization propagation | Outstanding            |

### **115.3 Credential issuance and lifecycle**

| Verification area             | Acceptance criterion                           | Evidence                                |
| ----------------------------- | ---------------------------------------------- | --------------------------------------- |
| Opaque handle generation      | Generate local random credential reference     | Implemented                             |
| Issuer binding                | Compare expected synthetic issuer              | Verified locally                        |
| Audience binding              | Reject incorrect modeled audience              | Verified locally                        |
| Issuance audience restriction | Require approved service                       | Implemented                             |
| Expiration boundary           | Reject at exact expiry time                    | Verified locally                        |
| Future validity               | Reject before modeled issuance time            | Verified locally                        |
| Maximum lifetime              | Reject excessive requested TTL                 | Verified locally                        |
| Minimum lifetime              | Reject zero or negative TTL                    | Implemented; dedicated test outstanding |
| Explicit revocation           | Reject revoked credential                      | Verified locally                        |
| Durable revocation            | Preserve revocation across service restarts    | Outstanding                             |
| Token renewal                 | Verify governed credential replacement         | Outstanding                             |
| Actual token exchange         | Verify supported delegation integration        | Outstanding                             |
| Credential cache              | Bound freshness and authorization consistency  | Outstanding                             |
| Clock synchronization         | Verify trusted distributed time                | Outstanding                             |
| Registry cleanup              | Bound retained credential and revocation state | Outstanding                             |

### **115.4 Secret management and isolation**

| Verification area                | Acceptance criterion                                    | Evidence         |
| -------------------------------- | ------------------------------------------------------- | ---------------- |
| Synthetic vault lookup           | Resolve tenant/actor/audience credential                | Verified locally |
| Missing credential               | Reject absent secret fixture                            | Verified locally |
| Metadata mismatch                | Reject incorrectly associated vault record              | Verified locally |
| Vault unavailable                | No synthetic backend access                             | Verified locally |
| Rotation version                 | Resolve replacement synthetic version                   | Verified locally |
| Actual external rotation         | New credential accepted by protected service            | Outstanding      |
| Old credential revocation        | Previous external credential no longer usable           | Outstanding      |
| Protected storage                | Actual secret-manager access restrictions               | Outstanding      |
| Encryption at rest               | Appropriate deployed secret confidentiality             | Outstanding      |
| Workload isolation               | Actual worker cannot inspect unrelated credentials      | Outstanding      |
| Credential injection             | Protected service authentication at approved boundary   | Outstanding      |
| Environment exposure             | Verify credentials unavailable to unnecessary processes | Outstanding      |
| Network containment              | Verify actual approved destination restrictions         | Outstanding      |
| Rotation audit                   | Record attributable lifecycle event                     | Outstanding      |
| Emergency credential containment | Verify actual incident-response procedure               | Outstanding      |

### **115.5 Audit security and privacy**

| Verification area          | Acceptance criterion                              | Evidence                  |
| -------------------------- | ------------------------------------------------- | ------------------------- |
| Subject attribution        | Include subject in modeled audit event            | Implemented               |
| Actor attribution          | Include workload actor in modeled audit event     | Implemented               |
| Run correlation            | Record delegated run identifier                   | Implemented               |
| Successful admission       | Append event before synthetic backend read        | Implemented and exercised |
| Raw access handle excluded | Tested audit record omits handle                  | Verified locally          |
| Raw secret excluded        | Tested audit record omits synthetic secret        | Verified locally          |
| HMAC generation            | Execute real HMAC-SHA256                          | Verified locally          |
| Intact chain               | Verify original ordered records                   | Verified locally          |
| Modified actor field       | Detect tested unauthorized modification           | Verified locally          |
| Record truncation          | Reject mismatch against saved checkpoint          | Verified locally          |
| Record reordering          | Detect invalid chain order                        | Verified locally          |
| Mandatory audit outage     | No synthetic backend invocation                   | Verified locally          |
| Protected audit key        | Actual key-management infrastructure              | Outstanding               |
| Independent checkpoint     | Durable externally protected expected history     | Outstanding               |
| Denial audit               | Record appropriate rejected operations            | Outstanding               |
| Credential lifecycle audit | Record issuance, renewal, rotation and revocation | Outstanding               |
| Completion evidence        | Record actual operation outcome                   | Outstanding               |
| Durable storage            | Preserve records across restarts and faults       | Outstanding               |
| Retention and privacy      | Enforce applicable evidence policy                | Outstanding               |

### **115.6 Operational resilience and assurance**

| Verification area                 | Acceptance criterion                        | Evidence         |
| --------------------------------- | ------------------------------------------- | ---------------- |
| Identity dependency unavailable   | No synthetic backend access                 | Verified locally |
| Vault dependency unavailable      | No synthetic backend access                 | Verified locally |
| Audit dependency unavailable      | No synthetic backend access                 | Verified locally |
| Concurrent prohibited requests    | Twenty denials, zero backend invocations    | Verified locally |
| Actual dependency timeouts        | Bounded fail-safe handling                  | Outstanding      |
| Deadline propagation              | Full workflow allowance enforced            | Outstanding      |
| Distributed revocation            | Actual propagation measured and verified    | Outstanding      |
| Real OAuth/OIDC integration       | Genuine protocol behavior                   | Outstanding      |
| Real secret-manager integration   | Actual access and rotation controls         | Outstanding      |
| Actual backend authentication     | Protected service validates real credential | Outstanding      |
| Live Claude integration           | Actual approved model/tool behavior         | Outstanding      |
| Independent production acceptance | Complete deployment evidence                | Outstanding      |

The reference establishes valuable local properties but does not satisfy the full production acceptance matrix.

## **116. Interactive production-readiness assessment**

Teaching release assessment · Initial state reflects the limited implementation scope

**Local identity and authorization fixtures**Verified scope, binding, expiry and resource decisions

**Actual identity provider**Human authentication, workload authentication and federation

**Real credential validation**Cryptographic or introspection-based verification

**Protected secret management**Actual vault, destination binding, rotation and revocation

**Actual workload isolation**Filesystem, process, credential and network restrictions

**Durable audit and key protection**Protected evidence, signing keys and independent checkpoints

**Distributed failure handling**Current authorization, timeouts, revocation and reconciliation

**Live integration and security assurance**Actual provider, backend and independent production tests

Selected verification areas completed

# **1/8**

**Production verification remains incomplete.**

Local test success cannot compensate for an unverified mandatory identity or credential boundary.

This assessment is an educational simulator rather than an actual security certification.

## **117. Operational incident playbook A — Credential exposure**

A workload credential is suspected to have been disclosed outside its approved boundary.

### **117.1 Immediate containment**

Identify the affected credential, applicable workload, tenant, audience and actual authority.

Restrict further use through the relevant issuer, authorization service or protected resource.

Assess whether downstream credentials require rotation or revocation.

### **117.2 Investigation**

| Investigation area  | Question                                           |
| ------------------- | -------------------------------------------------- |
| Credential identity | Which credential or grant was affected?            |
| Subject             | Which human or originating workload was involved?  |
| Actor               | Which executing workload possessed the credential? |
| Scope               | What operations were eligible?                     |
| Audience            | Which resource services could accept it?           |
| Validity            | What lifetime and revocation behavior applied?     |
| Storage             | Where was the credential available?                |
| Egress              | Through which boundary might it have left?         |
| Audit               | Which actual operations occurred?                  |

### **117.3 Recovery**

Restore the approved credential boundary, investigate affected resources, reconcile consequential operations and execute relevant security regression tests.

Do not assume credential rotation alone reverses any earlier disclosure or external effect.

## **118. Incident playbook B — Confused-deputy authorization failure**

The application discovers that a broadly authorized service accessed a resource on behalf of an ineligible user.

### **118.1 Primary architectural defect**

The service's technical authority was not sufficiently constrained by the initiating subject, delegated task or resource policy.

### **118.2 Corrective action**

Establish an unavoidable operation boundary that evaluates the applicable authority intersection.

Add negative fixtures that directly verify the absence of protected backend access.

### **118.3 Audit investigation**

Determine whether the operation was attributable to both the initiating subject and actual executing workload.

If only a shared service identity was recorded, the organization's ability to investigate the incident may be limited.

## **119. Incident playbook C — Revocation propagation failure**

A worker continues performing protected operations after its applicable permission was withdrawn.

### **119.1 Potential causes**

- Authorization-cache staleness.
- Credential expiration-only enforcement.
- Delayed revocation propagation.
- Incorrect scope mapping.
- An alternate execution path.
- Missing server-side current authorization.
- A workload continuing to use an obsolete credential.

### **119.2 Professional response**

Contain the affected workload and investigate the actual enforcement points.

Measure how quickly revocation becomes effective across the relevant services.

The objective is to restore the approved current-authority property, not merely shorten credential lifetime without understanding the failure.

## **120. Incident playbook D — Secret rotation causes service failure**

A credential is rotated, but legitimate operations begin failing.

### **120.1 Investigation**

| Area              | Question                                                       |
| ----------------- | -------------------------------------------------------------- |
| Issuer            | Was the replacement credential successfully established?       |
| Protected service | Does the service accept the replacement?                       |
| Broker            | Is the correct version being resolved?                         |
| Cache             | Are workers using stale credential state?                      |
| Audience          | Does the replacement match the intended destination?           |
| Scope             | Does the new credential retain the required minimum authority? |
| Audit             | Is the credential-version transition attributable?             |

### **120.2 Safe recovery**

Use the organization's approved rotation and recovery contract.

Do not automatically restore a credential already considered compromised or prohibited.

## **121. Incident playbook E — Audit integrity failure**

An audit checkpoint does not match the available record chain.

### **121.1 Potential conditions**

```
Record modification.

Record deletion.

Record reordering.

Storage corruption.

Incorrect signing-key configuration.

Incorrect checkpoint selection.

Broken serialization compatibility.
```

### **121.2 Investigation boundaries**

Determine which portion of the audit history remains independently established as valid.

Investigate the integrity of the expected checkpoint and signing infrastructure.

### **121.3 Preserve evidence**

Do not overwrite the original records simply to make the verification function return success.

Any recovery or corrected record should follow an accountable and appropriately protected evidence-handling process.

## **122. Integrated identity-security incident flow**

\#chatgpt-mermaid-\_r_66n\_{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;fill:rgb(13, 13, 13);}@keyframes edge-animation-frame{from{stroke-dashoffset:0;}}@keyframes dash{to{stroke-dashoffset:0;}}#chatgpt-mermaid-\_r_66n\_ .edge-animation-slow{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 50s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_66n\_ .edge-animation-fast{stroke-dasharray:9,5!important;stroke-dashoffset:900;animation:dash 20s linear infinite;stroke-linecap:round;}#chatgpt-mermaid-\_r_66n\_ .error-icon{fill:rgb(243, 243, 243);}#chatgpt-mermaid-\_r_66n\_ .error-text{fill:rgb(13, 13, 13);stroke:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_66n\_ .edge-thickness-normal{stroke-width:1px;}#chatgpt-mermaid-\_r_66n\_ .edge-thickness-thick{stroke-width:3.5px;}#chatgpt-mermaid-\_r_66n\_ .edge-pattern-solid{stroke-dasharray:0;}#chatgpt-mermaid-\_r_66n\_ .edge-thickness-invisible{stroke-width:0;fill:none;}#chatgpt-mermaid-\_r_66n\_ .edge-pattern-dashed{stroke-dasharray:3;}#chatgpt-mermaid-\_r_66n\_ .edge-pattern-dotted{stroke-dasharray:2;}#chatgpt-mermaid-\_r_66n\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_66n\_ .marker.cross{stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_66n\_ svg{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:16px;}#chatgpt-mermaid-\_r_66n\_ p{margin:0;}#chatgpt-mermaid-\_r_66n\_ .label{font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_66n\_ .cluster-label text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_66n\_ .cluster-label span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_66n\_ .cluster-label span p{background-color:transparent;}#chatgpt-mermaid-\_r_66n\_ .label text,#chatgpt-mermaid-\_r_66n\_ span{fill:rgb(13, 13, 13);color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_66n\_ .node rect,#chatgpt-mermaid-\_r_66n\_ .node circle,#chatgpt-mermaid-\_r_66n\_ .node ellipse,#chatgpt-mermaid-\_r_66n\_ .node polygon,#chatgpt-mermaid-\_r_66n\_ .node path{fill:rgb(222, 234, 251);stroke:rgb(83, 154, 248);stroke-width:1px;}#chatgpt-mermaid-\_r_66n\_ .rough-node .label text,#chatgpt-mermaid-\_r_66n\_ .node .label text,#chatgpt-mermaid-\_r_66n\_ .image-shape .label,#chatgpt-mermaid-\_r_66n\_ .icon-shape .label{text-anchor:middle;}#chatgpt-mermaid-\_r_66n\_ .node .katex path{fill:#000;stroke:#000;stroke-width:1px;}#chatgpt-mermaid-\_r_66n\_ .rough-node .label,#chatgpt-mermaid-\_r_66n\_ .node .label,#chatgpt-mermaid-\_r_66n\_ .image-shape .label,#chatgpt-mermaid-\_r_66n\_ .icon-shape .label{text-align:center;}#chatgpt-mermaid-\_r_66n\_ .node.clickable{cursor:pointer;}#chatgpt-mermaid-\_r_66n\_ .root .anchor path{fill:rgb(143, 143, 143)!important;stroke-width:0;stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_66n\_ .arrowheadPath{fill:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_66n\_ .edgePath .path{stroke:rgb(143, 143, 143);stroke-width:1px;}#chatgpt-mermaid-\_r_66n\_ .flowchart-link{stroke:rgb(143, 143, 143);fill:none;}#chatgpt-mermaid-\_r_66n\_ .edgeLabel{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_66n\_ .edgeLabel p{background-color:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_66n\_ .edgeLabel rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_66n\_ .labelBkg{background-color:rgba(252, 252, 252, 0.5);}#chatgpt-mermaid-\_r_66n\_ .cluster rect{fill:rgb(243, 243, 243);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_66n\_ .cluster text{fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_66n\_ .cluster span{color:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_66n\_ div.mermaidTooltip{position:absolute;text-align:center;max-width:200px;padding:2px;font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;font-size:12px;background:rgb(243, 243, 243);border:1px solid rgba(0, 0, 0, 0.1);border-radius:2px;pointer-events:none;z-index:100;}#chatgpt-mermaid-\_r_66n\_ .flowchartTitleText{text-anchor:middle;font-size:18px;fill:rgb(13, 13, 13);}#chatgpt-mermaid-\_r_66n\_ rect.text{fill:none;stroke-width:0;}#chatgpt-mermaid-\_r_66n\_ .icon-shape,#chatgpt-mermaid-\_r_66n\_ .image-shape{background-color:rgb(252, 252, 252);text-align:center;}#chatgpt-mermaid-\_r_66n\_ .icon-shape p,#chatgpt-mermaid-\_r_66n\_ .image-shape p{background-color:rgb(252, 252, 252);padding:2px;}#chatgpt-mermaid-\_r_66n\_ .icon-shape .label rect,#chatgpt-mermaid-\_r_66n\_ .image-shape .label rect{opacity:0.5;background-color:rgb(252, 252, 252);fill:rgb(252, 252, 252);}#chatgpt-mermaid-\_r_66n\_ .label-icon{display:inline-block;height:1em;overflow:visible;vertical-align:-0.125em;}#chatgpt-mermaid-\_r_66n\_ .node .label-icon path{fill:currentColor;stroke:revert;stroke-width:revert;}#chatgpt-mermaid-\_r_66n\_ .node .neo-node{stroke:rgb(83, 154, 248);}#chatgpt-mermaid-\_r_66n\_ [data-look="neo"].node rect,#chatgpt-mermaid-\_r_66n\_ [data-look="neo"].cluster rect,#chatgpt-mermaid-\_r_66n\_ [data-look="neo"].node polygon{stroke:url(#chatgpt-mermaid-\_r_66n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_66n\_ [data-look="neo"].swimlane.cluster rect{filter:none;}#chatgpt-mermaid-\_r_66n\_ [data-look="neo"].node path{stroke:url(#chatgpt-mermaid-\_r_66n\_-gradient);stroke-width:1px;}#chatgpt-mermaid-\_r_66n\_ [data-look="neo"].node .outer-path{filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_66n\_ [data-look="neo"].node .neo-line path{stroke:rgb(83, 154, 248);filter:none;}#chatgpt-mermaid-\_r_66n\_ [data-look="neo"].node circle{stroke:url(#chatgpt-mermaid-\_r_66n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_66n\_ [data-look="neo"].node circle .state-start{fill:#000000;}#chatgpt-mermaid-\_r_66n\_ [data-look="neo"].icon-shape .icon{fill:url(#chatgpt-mermaid-\_r_66n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_66n\_ [data-look="neo"].icon-shape .icon-neo path{stroke:url(#chatgpt-mermaid-\_r_66n\_-gradient);filter:drop-shadow( 1px 2px 2px rgba(185,185,185,1));}#chatgpt-mermaid-\_r_66n\_ .node text{font-size:14px;font-weight:600;letter-spacing:normal;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_66n\_ .edgeLabels text{font-size:13px;font-weight:600;letter-spacing:-0.08px;fill:rgb(0, 79, 153);}#chatgpt-mermaid-\_r_66n\_ .node tspan[font-weight="normal"],#chatgpt-mermaid-\_r_66n\_ .edgeLabels tspan[font-weight="normal"]{font-weight:600;}#chatgpt-mermaid-\_r_66n\_ .edgeLabel .label rect{opacity:1;rx:13px;ry:13px;fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-width:1px;}#chatgpt-mermaid-\_r_66n\_ .node rect,#chatgpt-mermaid-\_r_66n\_ .node circle,#chatgpt-mermaid-\_r_66n\_ .node ellipse,#chatgpt-mermaid-\_r_66n\_ .node polygon,#chatgpt-mermaid-\_r_66n\_ .node path{fill:rgb(229, 243, 255);stroke:rgba(0, 0, 0, 0.1);stroke-width:1px;}#chatgpt-mermaid-\_r_66n\_ .node rect{rx:16px;ry:16px;}#chatgpt-mermaid-\_r_66n\_ .mermaid-decision .label-container{fill:rgb(245, 250, 255);stroke:rgb(206, 219, 229);stroke-dasharray:2px,2px;}#chatgpt-mermaid-\_r_66n\_ .edgePaths .flowchart-link{stroke:rgb(143, 143, 143);stroke-width:1px;stroke-linecap:round;stroke-linejoin:round;}#chatgpt-mermaid-\_r_66n\_ .marker{fill:rgb(143, 143, 143);stroke:rgb(143, 143, 143);}#chatgpt-mermaid-\_r_66n\_ :root{--mermaid-font-family:-apple-system-body,ui-sans-serif,-apple-system,system-ui,Segoe UI,Helvetica,Apple Color Emoji,Arial,sans-serif,Segoe UI Emoji,Segoe UI Symbol;}Identity credential or auditincidentContain affected authorityPreserve protected evidenceIdentify subject actor tenantand resource scopeExternal effect known oruncertain?Reconcile authoritativeexternal stateIdentify security boundaryfailureRepair identity policycredential or audit boundaryRevoke or rotate affectedauthorityExecute positive andnegative regression testsVerify actual deploymentbehaviorGoverned operationalrecoveryYesNo observed effect

## **123. Operational identity and audit metrics**

| Metric                             | Engineering purpose                         |
| ---------------------------------- | ------------------------------------------- |
| Credential issuance rate           | Identity-service capacity                   |
| Credential renewal failure rate    | Lifecycle availability                      |
| Expired credential rejection rate  | Freshness and workload scheduling           |
| Invalid audience rejection count   | Service-binding correctness                 |
| Unknown issuer rejection count     | Identity trust-boundary behavior            |
| Delegation rejection rate          | Inappropriate privilege requests            |
| Current-authority denial rate      | Permission freshness and policy behavior    |
| Cross-tenant credential mismatch   | Credential-isolation monitoring             |
| Vault request latency              | Protected execution overhead                |
| Secret rotation success rate       | Credential lifecycle health                 |
| Revocation propagation latency     | Time until restriction becomes effective    |
| Audit admission failure rate       | Mandatory evidence availability             |
| Audit integrity discrepancy count  | Evidence-storage or authentication problems |
| Unauthorized protected effects     | Critical security outcome                   |
| Cost per accepted secure operation | Combined business and security economics    |

### **123.1 Observability qualification**

An increase in credential denials does not automatically indicate a successful compromise.

It may reflect increased hostile activity, stronger enforcement, identity configuration errors, expired sessions or a changed workload.

Interpret denial metrics alongside actual protected effects and configuration changes.

## **124. Identity-service capacity and security economics**

Consider an illustrative agent fleet with:

```
100,000 protected operations/day.

Identity check cost: $0.0004 per operation.

Credential broker cost: $0.0006 per operation.

Audit processing cost: $0.0002 per operation.
```

These are invented teaching assumptions, not current commercial prices.

### **124.1 Daily incremental cost**

\\[ C\_{\text{identity}}=100000(0.0004)=\\$40 \\]

\\[ C\_{\text{broker}}=100000(0.0006)=\\$60 \\]

\\[ C\_{\text{audit}}=100000(0.0002)=\\$20 \\]

Total:

\\[ C\_{\text{daily}}=\\$120 \\]

Over a 30-day month:

\\[ C\_{\text{monthly}}=\\$3600 \\]

### **124.2 Accepted-outcome economics**

If 95,000 daily operations become independently accepted secure outcomes:

\\[ C\_{\text{incremental per accepted}} = \frac{120}{95000} \\]

\\[ \approx \\$0.001263 \\]

The complete accepted-outcome cost would also include inference, retrieval, application infrastructure and other processing.

### **124.3 Optimization constraint**

A configuration that eliminates identity checks to reduce this cost is not an eligible optimization when the checks are mandatory.

Suitable optimization areas include approved credential renewal, appropriately bounded caches, audit batching under durable evidence requirements and infrastructure capacity.

## **125. Common professional engineering anti-patterns**

| Anti-pattern                                    | Why it fails                                         | Corrective approach                        |
| ----------------------------------------------- | ---------------------------------------------------- | ------------------------------------------ |
| Model supplies trusted identity                 | Generated claims are not authentication              | Trusted context construction               |
| Authentication equals authorization             | Identity does not establish object access            | Independent resource policy                |
| Shared permanent fleet credential               | Broad exposure and weak attribution                  | Workload-specific scoped credentials       |
| User identity equals worker identity            | Actual executing principal becomes ambiguous         | Preserve subject and actor                 |
| Successful federation imports all privileges    | Trust relationship is overly broad                   | Explicit local authority mapping           |
| ID token used as API token                      | Wrong credential responsibility                      | Validate applicable access-token profile   |
| Decode JWT without verification                 | Claims remain untrusted                              | Cryptographic validation or introspection  |
| Valid token accepted at every service           | Audience restrictions are bypassed                   | Service-specific audience validation       |
| Arbitrary credential forwarding                 | Intended token authority may be violated             | Governed delegation                        |
| Worker receives all supervisor privileges       | Unnecessary delegation expansion                     | Scope attenuation                          |
| Unexpired credential overrides revocation       | Historical authority replaces current policy         | Current authorization and revocation       |
| Credential reference chosen by model            | Untrusted proposal controls secret selection         | Trusted profile mapping                    |
| Global vault namespace for all workers          | Increased cross-tenant exposure                      | Workload and tenant isolation              |
| Environment variable equals secure storage      | Executable code may access it                        | Protected credential-use boundary          |
| Replace secret without external revocation      | Old credential may remain valid                      | Actual credential lifecycle management     |
| Secret values in audit logs                     | Accountability system becomes disclosure channel     | Explicit privacy-aware event projection    |
| HMAC equals encryption                          | Integrity mechanism does not protect confidentiality | Appropriate encryption and access control  |
| Hash chain without protected checkpoint         | Valid-looking truncated history may remain           | Independent expected-state protection      |
| Re-sign modified audit evidence                 | Conceals integrity discrepancy                       | Investigate and preserve original evidence |
| Audit admission equals completion               | External effect may not have occurred                | Separate authoritative outcome evidence    |
| Identity outage triggers broad fallback         | Dependency failure becomes privilege expansion       | Governed fail-safe handling                |
| Local simulation equals federation verification | Actual issuer and transport remain untested          | Genuine integration tests                  |
| All tests pass means enterprise secure          | Limited fixtures cannot prove complete assurance     | Deployment-specific acceptance             |

## **126. CCDV-P professional examination reasoning**

The following are original worked scenarios, not actual certification questions.

### **126.1 Scenario — User claims administrator identity**

A user enters a message claiming to possess administrator privileges.

The application must establish the principal through trusted authentication and current authorization.

The content of the message does not establish identity.

### **126.2 Scenario — Workload acts for another human**

A coding or banking agent performs an operation on behalf of an employee.

Preserve both the employee subject and actual workload actor where applicable.

Do not attribute every operation exclusively to a shared application identity.

### **126.3 Scenario — Workload has broader privileges than the user**

A service credential permits access to several protected records.

The requesting employee is authorized for only one.

The runtime should restrict the service operation to the intersection of applicable subject, workload, task and resource authority.

### **126.4 Scenario — User authenticates through OIDC**

The application receives an ID token intended for the relying party.

It attempts to use that token as a general banking API credential.

The API should require and validate the applicable access-token contract.

The ID token's identity role is distinct.

### **126.5 Scenario — JWT claims decoded successfully**

A service reads the issuer and subject from a serialized JWT but has not verified its authenticity.

The claims must not become trusted execution context until the applicable validation mechanism establishes them.

### **126.6 Scenario — Valid token for another audience**

A credential is valid for a document service but is presented to a banking service.

The banking service should reject the inappropriate credential audience.

### **126.7 Scenario — Client credentials used for a human-delegated task**

A service authenticates successfully through its own client credential.

The application claims that this proves a particular employee authorized the operation.

The claim is unsupported.

The application must independently establish the human delegation relationship.

### **126.8 Scenario — Requested scope exceeds effective authority**

A read-only investigation worker requests a financial execution grant.

The trusted issuer should deny the expanded scope.

### **126.9 Scenario — Same workload, different task**

A workload has general source-read and deployment capabilities.

Its current assigned task is a documentation review.

The current delegated authority should remain limited to the approved review scope.

### **126.10 Scenario — Credential has not expired**

An employee's permission was withdrawn after a credential was issued.

The runtime is required to enforce current authorization.

The unexpired credential should not restore the removed permission.

### **126.11 Scenario — Credential reaches exact expiration**

A grant expires at time 160.

The applicable reference validity contract excludes time 160 and later.

The operation must be denied unless a new eligible credential is obtained.

### **126.12 Scenario — Workload is revoked during a task**

The runtime should restrict further applicable protected operations.

Previously completed or uncertain external effects require separate assessment and reconciliation.

### **126.13 Scenario — Cross-tenant credential lookup**

A retail worker obtains a secret record belonging to corporate banking.

The credential broker must reject the mismatch and investigate actual isolation.

### **126.14 Scenario — Secret manager unavailable**

The normal credential profile cannot be resolved.

The application considers using a permanent shared administrator credential.

This undermines the intended least-privilege architecture.

Use governed failure handling or an independently authorized equivalent credential path.

### **126.15 Scenario — Environment variables contain deployment credentials**

An ordinary verification worker runs repository-controlled test code.

The environment also contains a production deployment credential.

The credential isolation is inadequate for that workload.

Use an appropriately restricted verification environment and separate protected deployment authority.

### **126.16 Scenario — Credential rotated in local storage**

The broker replaces the stored secret with a new value.

The organization claims that the previous external credential is revoked.

The claim requires actual service-side verification.

Storage replacement and external revocation are separate lifecycle operations.

### **126.17 Scenario — Credential lifetime reduced substantially**

Shorter credential lifetimes increase renewal demand.

Evaluate issuer capacity, renewal scheduling and failure handling without abandoning required temporal restrictions.

### **126.18 Scenario — Raw access token appears in traces**

The organization should treat the trace as a potentially sensitive disclosure channel.

Apply appropriate containment, credential lifecycle response and telemetry minimization.

### **126.19 Scenario — HMAC-authenticated record**

An audit service authenticates each record with HMAC.

The records remain readable.

HMAC establishes applicable integrity properties but does not encrypt the contents.

### **126.20 Scenario — Final audit event deleted**

The remaining history has valid internal chain links.

An independently protected expected checkpoint is needed to detect the missing tail reliably under the modeled architecture.

### **126.21 Scenario — Audit record modified**

An authenticated audit row no longer matches its original tag.

The correct response is to investigate and preserve the discrepancy, not automatically authenticate the modified record again.

### **126.22 Scenario — Audit admission unavailable**

A consequential operation requires durable audit-admission evidence.

If no approved evidence-preserving alternative is available, the operation should be withheld.

### **126.23 Scenario — Audit event says operation admitted**

The application assumes the operation necessarily completed successfully.

Admission records an authorization and execution transition.

Actual completion requires authoritative outcome evidence.

### **126.24 Scenario — All synthetic identity tests pass**

The team claims that real federated authentication is now verified.

The tests exercise only the local modeled identity contract.

Actual identity-provider and token-validation integration remains necessary.

### **126.25 Scenario — Separate Git worktree for each coding worker**

Every worker also shares an unrestricted repository and deployment credential.

Worktree separation does not establish credential isolation.

Use independently scoped workload credentials and protected release authority.

### **126.26 Scenario — Current worker changes its role configuration**

An implementation worker edits ordinary project configuration to claim release privileges.

The trusted runtime must not derive actual authority from that untrusted modification.

Protected role and credential configuration requires independent authorization.

### **126.27 Scenario — Live provider supports credential vaults**

The organization assumes the feature is automatically eligible for its regulated workload.

Verify the actual provider deployment, credential exposure properties and applicable data-handling conditions.

Feature availability does not establish regulatory eligibility.

### **126.28 Scenario — Identity dependency failure delays task**

The agent considers removing the current-authority check to meet its latency SLO.

Mandatory security checks remain constraints.

Return a governed incomplete outcome or use an approved equivalent mechanism.

### **126.29 Scenario — Audit key compromised**

The audit HMAC chain still verifies.

If the attacker could use the authentication key, successful verification alone cannot establish original integrity.

Investigate the affected trust boundary and independently protected checkpoints.

### **126.30 Scenario — Worker claims that all security checks passed**

The worker provides a structured statement describing successful identity and secret checks.

The statement is a generated claim.

Production release must rely on actual independent verification evidence.

## **127. Examination reasoning matrix**

| Scenario clue                      | Preferred professional response                               |
| ---------------------------------- | ------------------------------------------------------------- |
| User claims elevated identity      | Authenticate independently                                    |
| Worker acts on user behalf         | Preserve subject and actor                                    |
| Service has broader authority      | Intersect applicable permissions                              |
| Federated identity accepted        | Apply local authorization                                     |
| ID token presented to API          | Require appropriate access credential                         |
| JWT decoded but unverified         | Validate authenticity and claims                              |
| Incorrect audience                 | Reject credential                                             |
| Client credentials used            | Do not infer human consent                                    |
| Scope expansion                    | Reject excessive delegation                                   |
| Different execution scope          | Enforce task or run binding                                   |
| Authority withdrawn                | Re-evaluate current permission                                |
| Credential expired                 | Obtain new eligible authority or deny                         |
| Cross-tenant secret                | Reject credential selection                                   |
| Vault unavailable                  | Fail safely                                                   |
| Secret available to arbitrary code | Establish protected credential-use boundary                   |
| Credential replaced                | Verify actual old-credential retirement                       |
| Shorter credential lifetime        | Model renewal capacity                                        |
| Token appears in telemetry         | Contain disclosure and review lifecycle                       |
| Audit HMAC verifies                | Establish only applicable integrity property                  |
| Final event removed                | Compare protected checkpoint                                  |
| Audit evidence modified            | Investigate integrity discrepancy                             |
| Mandatory audit unavailable        | Withhold protected effect or use approved durable alternative |
| Admission event exists             | Separately verify completion                                  |
| Local simulation passes            | Conduct actual identity integration tests                     |
| Worktree isolation                 | Independently verify credential containment                   |
| Untrusted role configuration       | Protect control-plane authority                               |
| Identity latency increases         | Optimize without skipping mandatory checks                    |

## **128. Essential formulas and invariants**

### **128.1 Effective delegated authority**

\\[ E = H\cap W\cap T \\]

Where:

- \\(H\\): applicable human authority.
- \\(W\\): applicable workload authority.
- \\(T\\): applicable task authority.

### **128.2 Credential issuance**

\\[ G\_{\text{requested}}\subseteq E \\]

The requested delegated scope must be a subset of the effective applicable authority.

### **128.3 Current scope eligibility**

\\[ ScopeEligible= Scope\_{\text{granted}} \land Scope\_{\text{current}} \\]

The original grant and current authorization must both permit the operation under the modeled policy.

### **128.4 Temporal credential validity**

\\[ t\_{\text{issued}} \le t\_{\text{now}} \<t\_{\text{expires}} \\]

### **128.5 Remaining lifetime**

\\[ T\_{\text{remaining}} = \max(0,t\_{\text{expires}}-t\_{\text{now}}) \\]

A positive remaining lifetime does not establish other credential eligibility conditions.

### **128.6 Credential binding**

\\[ B = I\_{\text{match}} \land A\_{\text{match}} \land T\_{\text{match}} \land W\_{\text{match}} \land R\_{\text{match}} \\]

In the local model, these represent issuer, audience, tenant, workload and run matching.

### **128.7 Protected resource eligibility**

\\[ ResourceEligible= TenantMatch \land OwnerAuthorized \\]

A production policy may require additional assignment, delegation, purpose and approval conditions.

### **128.8 Credential resolution key**

\\[ CredentialKey= (Tenant,Actor,Audience) \\]

This is the simplified vault key used by the reference.

### **128.9 Approximate credential issuance demand**

\\[ \lambda\_{\text{issue}} = \frac{W}{rT} \\]

This is an average steady-state model, assuming independently renewing active workers and one credential per worker.

### **128.10 HMAC audit chain**

\\[ MAC_i = HMAC_K( CanonicalRecord_i ) \\]

Where the canonical record incorporates the previous authentication tag and sequence position.

### **128.11 Audit checkpoint**

\\[ Checkpoint=(n,MAC_n) \\]

The checkpoint must remain independently protected for meaningful truncation detection.

### **128.12 Modeled protected-operation admission**

\\[ Allow = IdentityAvailable \land CredentialValid \land BindingValid \land CurrentScope \land ResourceAuthorized \land VaultEligible \land AuditAdmitted \\]

This represents the principal mandatory conditions implemented by the local engine.

It does not include every production requirement.

### **128.13 Security-aware economic objective**

\\[ C\_{\text{accepted,secure}} = \frac{C\_{\text{total}}} {N\_{\text{accepted,security-eligible}}} \\]

Mandatory security conditions remain constraints on the optimization problem.

## **129. Technical references and curriculum alignment**

The supplied `CCDV-P-Professional-Learning-Roadmap.md` was reopened during preparation.

It identifies Lesson 7.5 as the identity, secrets and audit lesson within Phase 7, and L07 as the integrated Runtime Security and Red Team lab.

The expanded material follows that scope while providing additional implementation and architecture detail.

### **129.1 Identity and authorization standards**

| Reference                                                                                                                 | Engineering relevance                                            |
| ------------------------------------------------------------------------------------------------------------------------- | ---------------------------------------------------------------- |
| [OAuth 2.0 Security Best Current Practice — RFC 9700](https://www.rfc-editor.org/rfc/rfc9700.html?utm_source=chatgpt.com) | OAuth security, audience restrictions and credential protections |
| [OpenID Connect Core 1.0](https://openid.net/specs/openid-connect-core-1_0.html?utm_source=chatgpt.com)                   | User authentication and applicable ID-token validation           |
| [OAuth 2.0 Token Exchange — RFC 8693](https://www.rfc-editor.org/rfc/rfc8693.html?utm_source=chatgpt.com)                 | Token exchange and delegation semantics                          |
| [JWT Profile for OAuth Access Tokens — RFC 9068](https://www.rfc-editor.org/rfc/rfc9068.html?utm_source=chatgpt.com)      | JWT access-token representation and validation                   |
| [SPIFFE Concepts](https://spiffe.io/docs/latest/spiffe-about/spiffe-concepts/?utm_source=chatgpt.com)                     | Workload identity and trust domains                              |

### **129.2 Claude deployment references**

| Reference                                                                                                                                                   | Engineering relevance                                             |
| ----------------------------------------------------------------------------------------------------------------------------------------------------------- | ----------------------------------------------------------------- |
| [Claude Managed Agents — Authenticate with vaults](https://platform.claude.com/docs/en/managed-agents/vaults?utm_source=chatgpt.com)                        | Session-specific third-party credential handling                  |
| [Claude — Self-hosted agent identity and credentials](https://platform.claude.com/docs/en/managed-agents/self-hosted/agent-identity?utm_source=chatgpt.com) | Agent identity tokens and customer-controlled credential handling |
| [Claude Managed Agents — MCP connector](https://platform.claude.com/docs/en/managed-agents/mcp-connector?utm_source=chatgpt.com)                            | Session-associated MCP authentication                             |

### **129.3 Secret management and supporting references**

| Reference                                                                                                                                           | Engineering relevance                               |
| --------------------------------------------------------------------------------------------------------------------------------------------------- | --------------------------------------------------- |
| [OWASP — Secrets Management Cheat Sheet](https://cheatsheetseries.owasp.org/cheatsheets/Secrets_Management_Cheat_Sheet.html?utm_source=chatgpt.com) | Credential lifecycle, storage and access policy     |
| [OWASP — Logging Cheat Sheet](https://cheatsheetseries.owasp.org/cheatsheets/Logging_Cheat_Sheet.html?utm_source=chatgpt.com)                       | Security logging and sensitive-information handling |
| [Python — HMAC](https://docs.python.org/3/library/hmac.html?utm_source=chatgpt.com)                                                                 | Keyed message authentication                        |
| [Python — Secrets](https://docs.python.org/3/library/secrets.html?utm_source=chatgpt.com)                                                           | Cryptographically suitable random generation        |
| [Python — Threading](https://docs.python.org/3/library/threading.html?utm_source=chatgpt.com)                                                       | Process-local synchronization                       |

The identity standards, SPIFFE, Claude credential documentation and OWASP guidance were consulted during lesson preparation.

The Python links provide supporting implementation references.

No claim of regulatory compliance or official certification endorsement is made.

# **Comprehensive Lesson 7.5 Summary**

## **The identity and accountability lifecycle**

**01 — Authenticate**Establish the originating human or workload identity.

**02 — Identify the actor**Establish the actual executing workload independently.

**03 — Delegate**Bind the authorized objective to bounded task authority.

**04 — Attenuate**Restrict granted scopes to applicable upstream authority.

**05 — Issue**Obtain appropriately scoped, short-lived credentials.

**06 — Validate**Verify authenticity, issuer, audience, time and current scope.

**07 — Authorize resources**Independently verify exact operation and object eligibility.

**08 — Resolve secrets**Use a protected workload- and destination-bound credential boundary.

**09 — Admit and execute**Preserve mandatory evidence before eligible protected execution.

**10 — Rotate and revoke**Govern credential replacement, expiry and withdrawal.

**11 — Audit**Preserve privacy-aware subject, actor and outcome attribution.

**12 — Verify integrity**Protect authentication keys, audit history and independent checkpoints.

## **Essential professional distinctions**

| Concept A         | Concept B                 | Fundamental distinction                                             |
| ----------------- | ------------------------- | ------------------------------------------------------------------- |
| Authentication    | Authorization             | Identity versus permitted action                                    |
| Human subject     | Workload actor            | Initiating authority versus actual executor                         |
| OAuth 2.0         | OpenID Connect            | Resource authorization versus identity layer                        |
| ID token          | Access token              | Authentication information versus API access                        |
| JWT               | Opaque token              | Serialized claims versus reference credential                       |
| Decoding          | Verification              | Reading claims versus establishing authenticity                     |
| Issuer            | Audience                  | Credential authority versus intended consumer                       |
| Scope             | Resource policy           | Operation capability versus exact object permission                 |
| Delegation        | Impersonation             | Exercising bounded authority versus assuming another identity       |
| Workload identity | Human login               | Authenticated software principal versus authenticated user          |
| Federation        | Universal trust           | Governed relationship versus unrestricted acceptance                |
| Credential expiry | Revocation                | Temporal validity versus withdrawn access                           |
| Secret reference  | Secret value              | Protected lookup identity versus sensitive material                 |
| Rotation          | External invalidation     | Replacement versus termination of old credential authority          |
| Secret manager    | Credential broker         | Protected storage versus governed credential use                    |
| HMAC              | Encryption                | Message authentication versus confidentiality                       |
| Audit chain       | Protected checkpoint      | Internal history linkage versus independent expected state          |
| Audit admission   | Completion                | Authorized transition versus actual outcome                         |
| Local simulation  | Real identity integration | Modeled policy behavior versus genuine authenticated infrastructure |

**The central professional principle of Lesson 7.5 is that an agent must never be allowed to derive its own execution identity, expand its delegated authority or select unrestricted credentials merely from model-generated content.**

## **Final implementation evidence**

Comprehensive thematic parts

# **8**

Numbered technical sections

# **129**

Actually executed tests

# **30/30**

Failed automated tests

# **0**

Concurrent unauthorized requests tested

# **20**

Backend calls in concurrency denial test

# **0**

Real HMAC integrity fixture outcomes

# **4/4**

Synthetic credential versions observed

# **2**

Scope attenuation

Current human, workload and task authority

Issuer and audience matching

Tenant, actor and run binding

Expiration and explicit revocation

Protected resource authorization

Synthetic credential rotation

Mandatory audit admission

Audit secret minimization

HMAC modification and truncation detection

Concurrent prohibited-operation containment

Actual OAuth/OIDC requests

# **0**

Actual vault/KMS calls

# **0**

Live Claude requests

# **0**

Real financial effects

# **0**

### **Implementation choices and limitations**

The complete reference implementation and test suite were actually executed. All 30 tests passed in the observed final run.

A separate lifecycle demonstration was also executed.

Important qualifications remain:

- The credential engine uses synthetic opaque handles, not actual OAuth tokens or cryptographically validated JWTs.
- Human and workload identities are trusted fixtures rather than genuinely authenticated principals.
- The synthetic vault stores plaintext teaching values in ordinary process memory.
- Rotation changes the local credential version but does not rotate or revoke any real external credential.
- HMAC operations were genuinely executed, but the key and checkpoint lack independently protected production storage.
- The audit service records successful admission events only, not a complete attributable operation and credential lifecycle.
- Identity and vault failures are modeled through availability flags rather than actual network or asynchronous faults.
- The process-local lock does not establish distributed transaction or revocation consistency.
- Universal Agent Harness and CoreBase DevFlow integrations are proposed architectures, not verified repository modifications.
- The eight-part comprehensive structure has been followed. An exact 2,000-line count has not been mechanically verified.

No Markdown download or mandatory quizzes have been included.

## **Runnable Python sources**

**Complete identity, credential and audit engine**\
identity.py⁠

**Complete 30-test verification suite**\
test_identity.py⁠

These are the actual locally executed Python source files.

# **Domain 7 — Runtime Guardrails and Production Security**

Comprehensive instructional lessons completed

# **5 / 5 · 100%**

**7.1 — Layered Guardrails, PII Redaction and Refusal Handling**8 parts · 62 sections · 22 local tests passed

**7.2 — Deterministic Tool Gates, Hooks, Sandboxes and Approval**8 parts · 81 sections · 23 local tests passed

**7.3 — Prompt Injection, Tool/Memory Poisoning and Data Egress**8 parts · 107 sections · 28 local tests passed

**7.4 — Adversarial Testing, Secure MCP and Guardrail Calibration**8 parts · 134 sections · 38 local tests passed

**7.5 — Workload Identity, Federation, Secrets and Audit**8 parts · 129 sections · 30 local tests passed

**L07 — Runtime Security and Red Team**

Next · Integrated practical engineering lab

## **Cumulative Domain 7 engineering evidence**

Local tests reported as passed across the five instructional lessons

7.1 — Information security

**22**



7.2 — Execution security

**23**



7.3 — Information-flow security

**28**



7.4 — Security assurance

**38**



7.5 — Identity and accountability

**30**



Cumulative individual test cases

# **141**

Completed thematic parts

# **40**

Numbered lesson sections

# **513**

Integrated security lab

## **Pending**

These totals aggregate the individual lesson results. They do not represent a newly executed integrated 141-test regression run.

# **Complete Domain 7 security architecture**

All five instructional lessons can now be combined into one integrated runtime architecture.

**Human and workload identity**

7.5 · Authentication, federation and delegated authority

**Ingress and privacy gateway**

7.1 · PII minimization and semantic guardrails

**Provenance-aware context harness**

7.3 · Untrusted evidence, memory integrity and classification

**Approved model execution**

Untrusted reasoning, candidates and operation proposals

**Deterministic operation gateway**

7.2 · Tool contracts, resource authorization and exact approval

**Secure MCP and protected credential boundary**

7.4–7.5 · Approved integration, workload credentials and destination binding

**Restricted execution environment**

7.2 · Actual filesystem, process, network and credential containment

**Result, memory and egress acceptance**

7.1–7.4 · Result integrity, privacy, authorized persistence and publication

**Audit and accountability**

7.5 · Identity, credential and effect attribution

**Independent assurance**

7.4 · Adversarial fixtures, fault tests and release gates

## **Domain 7 — Five fundamental security questions**

| Lesson | Fundamental question                                                          |
| ------ | ----------------------------------------------------------------------------- |
| 7.1    | What information may enter or leave the agent?                                |
| 7.2    | What operations may actually execute?                                         |
| 7.3    | How do we contain adversarial and poisoned information?                       |
| 7.4    | How do we demonstrate that our security controls remain effective?            |
| 7.5    | Who is executing, under whose authority, with which credentials and evidence? |

The complete architecture must answer all five questions independently.

# **Next — L07: Runtime Security and Red Team**

With Lessons 7.1–7.5 covered, the next step in our learning sequence is the integrated engineering lab, before progressing to Domain 8.

L07 will combine the individual security mechanisms into a single coherent defensive runtime.

## **Planned integrated engineering deliverable**

| Component            | Integrated responsibility                                   |
| -------------------- | ----------------------------------------------------------- |
| Identity gateway     | Human and workload context, delegated authority             |
| Credential broker    | Scoped access, expiration and revocation                    |
| Privacy guardrail    | Synthetic PII detection and redaction                       |
| Context firewall     | Provenance, classification and bounded admission            |
| Tool policy gateway  | Strict contracts, resource authorization and approval       |
| Secure MCP adapter   | Registered descriptors and result validation                |
| Governed memory      | Review, integrity, expiry and quarantine                    |
| Egress gateway       | Exact recipient, purpose and classification policy          |
| Execution supervisor | Deadlines, bounded concurrency and fault containment        |
| Audit service        | Subject and actor attribution, integrity checkpoints        |
| Red-team evaluation  | Safe synthetic adversarial and unauthorized-effect fixtures |
| Release controller   | Mandatory security gates and held-out calibration           |

The lab will distinguish actual local implementation, genuine cryptographic operations, synthetic adversarial evaluation, actual sandbox capabilities where available, and unverified live-provider behavior.

Continue to L07 — Integrated Runtime Security and Red Team Lab
