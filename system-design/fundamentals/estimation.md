---
status: learning
tags: [system-design, concepts]
updated: 2026-12
---

# Estimation

## CPU calculation

Task duration: Time to process a request

```markup
RPS = No of CPU * (1 / Task duration)
No of CPU = RPS * Task duration
Example: 1 request takes 1ms to process
				No of CPU = 10000 request * 0.008 = 80
```

## Memory calculation

```markup
RPS = (Total RAM / Task memory usage) * (1 / Task duration)
=> Total RAM = RPS * Task duration * Task memory usage
Example: 1 request takes 1ms to process and 4GB ram
				Total RAM = 10000 * 0.008 * 4 = 320GB
```
