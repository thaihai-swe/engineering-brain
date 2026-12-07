---
Tags: []
---
# grokking-the-product-architecture-interview
> [!note]+ **Types of APIs**
>
> | **API type** | **Authentication type** | **Potential users** | **Examples** |
> | --- | --- | --- | --- |
> | Public APIs | Publicly accessible with API keys | B2C (business-to-consumer) | Google Maps, Weather APIs |
> | Private APIs | No authentication | B2B (business-to-business), B2C, B2E (business-to-employee) | Educative APIs for creating courses |
> | Partner APIs | Authorized access with access tokens/license | B2B, B2C | Amazon APIs for partners |
> | Composite APIs | Depends on the connected API's authentication | B2B, B2C, B2E | Payment APIs (Stripe, PayPal) |
> [!note]+ Characteristics of a good API
>
> | **Characteristics** | **Explanation** |
> | --- | --- |
> | Separation between API specification and its implementation | • Includes separation between the specification and its implementation, that is, the behavior with the internal structural details<br>• Clean designs allow iterative improvements and changes to the API implementation |
> | Concurrency | • Amount of API calls that can be active simultaneously in a specified period<br>• Useful in ensuring that computing resources are available for all users |
> | Dynamic rate-limiting | • Strategy to limit access to API within a timeframe <br>• Avoids overwhelming the API with an onslaught of requests |
> | Security | • Well-defined security mechanisms for authentication and authorization protocols that will define who can access the API and what parts of the API they can access |
> | Error warnings and handling | • Allows error handling effectively to prevent frustration on the consumer end <br>• Reduces debugging efforts for developers |
> | Architectural styles of an API | • Possible to follow different architectural styles according to its requirements |
> | Minimal but comprehensive and cohesive | • API should be as terse as possible but fulfill its goals |
> | Stateless or state-bearing | • API functions can be stateless and/or maintain their state, but idempotency (operations that yield the same result when they are performed multiple times [Source: Wikipedia]) is a desired feature |
> | User adoption | • APIs that have good adoption often have a devoted user community that helps improve the API over many iterations |
> | <br>Fault tolerance | • Failures are inevitable, but a well-designed API can be made fault-tolerant by using mechanisms that ensure the continued operation of the API, even if some components malfunction |
> | Performance measurement | • There should be appropriate provisions for collecting monitoring data and early warning systems |
