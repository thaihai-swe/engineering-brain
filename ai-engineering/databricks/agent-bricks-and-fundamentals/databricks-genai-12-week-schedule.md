---
status: learning
tags: [ai-engineering, databricks, agent-bricks-and-fundamentals]
updated: 2026-12
---

# Databricks Generative AI Engineer Associate — Exact 12-Week Course and Practical Schedule

**Starting point:** Basic Python, Databricks Fundamentals completed, full Databricks Partner Academy and workspace access.  
**Study commitment:** 20–25 hours per week (approximately 240–300 hours total).  
**Goals:** Prepare for the Databricks Certified Generative AI Engineer Associate exam and build a production-style enterprise AI agent.

> **Course-name accuracy:** **Confirmed** titles were visible in your Partner Academy screenshot. **Search topic** entries are recommended searches, *not verified exact course titles*. Course availability and exam objectives can change. Consult the current official certification exam guide.

## Week 1 — Python and Databricks Basics

**Academy courses**
- **Generative AI Fundamentals** — **Confirmed**
- `Python for Data Engineering` / `PySpark` — **Search topic**

**Practical exercises**
1. Create a Databricks Python notebook and run cells.
2. Practice Python functions, lists, dictionaries, JSON, and exception handling.
3. Load a CSV and inspect it with a Spark DataFrame.
4. Explore workspace navigation, compute, notebooks, and catalogs.

**Deliverable:** Notebook that loads and transforms sample data.

## Week 2 — GenAI Fundamentals and Delta Lake

**Academy courses**
- **Generative AI Fundamentals Accreditation** — **Confirmed**
- `Delta Lake Fundamentals` — **Search topic**

**Practical exercises**
1. Complete the Generative AI Fundamentals Accreditation.
2. Create a Delta table from CSV data.
3. Practice SQL `SELECT`, `INSERT`, `UPDATE`, and `MERGE` where supported.
4. Explain LLMs, tokens, context windows, prompts, and embeddings.

**Deliverable:** GenAI accreditation and Delta Lake notebook.  
**Exam milestone:** First foundational accreditation.

## Week 3 — Unity Catalog and Data Security

**Academy courses**
- `Unity Catalog` / `Data Governance` — **Search topic**
- `Databricks SQL Fundamentals` — **Search topic**

**Practical exercises**
1. Explore catalogs, schemas, tables, and volumes.
2. Create a schema and table if your permissions allow.
3. Practice SQL joins and aggregations.
4. Inspect permissions and lineage; document least-privilege access.

**Deliverable:** Governed enterprise-style dataset.

## Week 4 — RAG and Agent Bricks

**Academy course**
- **Building RAG Agents with Agent Bricks** — **Confirmed**

**Practical exercises**
1. Create 15–20 synthetic company policy documents.
2. Compare text-chunking strategies.
3. Build document Q&A with available Agent Bricks capabilities.
4. Test answers for grounding and source citations.

**Deliverable:** First working RAG chatbot.

## Week 5 — Vector Search and Retrieval

**Academy course**
- `Databricks Vector Search` — **Search topic**

**Practical exercises**
1. Generate embeddings using an available endpoint.
2. Configure a vector index if your workspace supports it.
3. Compare retrieval results on 20 questions.
4. Experiment with chunk size, top-k retrieval, and unanswerable questions.

**Deliverable:** RAG application with measurable retrieval quality.

## Week 6 — Build Agentic Applications

**Academy course**
- **Building Agentic Applications on Databricks** — **Confirmed**

**Practical exercises**
1. Build a tool to look up policy owners.
2. Add a simulated support-ticket creation tool.
3. Build an agent that selects between retrieval and tools.
4. Test malformed tool arguments and unauthorized requests.

**Deliverable:** Working tool-calling enterprise AI agent.  
**Exam milestone:** Demonstrate RAG, grounding, and tool calling without following a tutorial.

## Week 7 — MLflow and Agent Evaluation

**Academy courses**
- **Agent Evaluation on Databricks** — **Confirmed**
- `MLflow` / `MLflow for GenAI` — **Search topic**

**Practical exercises**
1. Create 40 labeled evaluation questions.
2. Trace retrieval, model responses, and tool calls.
3. Evaluate correctness, groundedness, and abstention.
4. Categorize failures and improve prompts.

**Deliverable:** Evaluation dataset and baseline report.

## Week 8 — Model Serving and Deployment

**Academy courses**
- **Deploying and Monitoring Agent Applications on Databricks** — **Confirmed**
- `Databricks Model Serving` — **Search topic**

**Practical exercises**
1. Deploy your agent using supported workspace capabilities.
2. Call the deployed endpoint from Python.
3. Test authentication, latency, and error handling.
4. Build a minimal chat interface or API demo.

**Deliverable:** Deployed and callable AI agent.

## Week 9 — MLOps, Pipelines, and Monitoring

**Academy courses**
- `MLOps Fundamentals` — **Search topic**
- `Lakeflow` / `Data Engineering` — **Search topic**

**Practical exercises**
1. Build a repeatable document ingestion process.
2. Add agent regression tests.
3. Capture traces, latency, and failure metrics.
4. Document rollback, secrets management, and access controls.

**Deliverable:** Production-style operations runbook.

## Week 10 — Exam Guide and Knowledge Gaps

**Academy course**
- **Preparing for Databricks Certification Exams** — **Confirmed**

**Practical exercises**
1. Obtain the **current official Generative AI Engineer Associate exam guide**.
2. Map every exam objective to notes, courses, and hands-on exercises.
3. Review model selection, retrieval, evaluation, deployment, and any other topics required by the current guide.
4. Complete a timed practice assessment.

**Deliverable:** Exam coverage map and baseline mock score.  
**Exam milestone:** First timed mock assessment.

## Week 11 — Mock Exams and Targeted Revision

**Academy activity:** Revisit confirmed courses and any supplementary Academy content matching your weak areas; no additional exact course title is assumed.

**Practical exercises**
1. Complete two timed mock assessments.
2. Review each incorrect answer and explain why alternatives are wrong.
3. Repeat labs for weak objectives.
4. Finish your portfolio README, architecture diagram, and demonstration.

**Deliverable:** Completed portfolio and documented exam weak areas.  
**Exam milestone:** Aim for consistent results on representative practice questions; **85% is a personal study target, not an official passing score**.

## Week 12 — Final Revision and Exam Readiness

**Academy activity:** Targeted review against the current official exam guide.

**Practical exercises**
1. Complete a final representative mock assessment.
2. Explain architecture trade-offs without notes.
3. Run end-to-end regression tests against your agent.
4. Book the official certification exam **only if ready**.

**Deliverable:** Exam readiness decision and polished portfolio.  
**Exam milestone:** Potential certification exam, subject to readiness and exam availability.

---

## Portfolio Project: Enterprise AI Knowledge Assistant

Build a project incrementally from Weeks 3–9:

1. **Data:** Synthetic company policies and FAQs stored in Delta tables and governed volumes.
2. **Retrieval:** Document chunking, embeddings, and vector search.
3. **Agent:** RAG answers with citations and at least two approved tools.
4. **Evaluation:** At least 40 questions covering answerable, ambiguous, unanswerable, and adversarial cases.
5. **Deployment:** Supported serving endpoint or equivalent workspace deployment.
6. **Operations:** MLflow tracing, error handling, authentication, and a documented rollback approach.
7. **Portfolio:** Sanitized GitHub repository with source code, README, architecture diagram, evaluation summary, and setup instructions.

## Suggested Weekly Time Allocation (22 hours)

| Day | Activity | Hours |
|---|---|---:|
| Monday | Partner Academy lessons | 3 |
| Tuesday | Databricks hands-on labs | 3 |
| Wednesday | Python and technical concepts | 3 |
| Thursday | Implementation exercises | 3 |
| Friday | Review and practice questions | 3 |
| Saturday | Portfolio project | 5 |
| Sunday | Revision or rest | 2 |
| **Total** | | **22** |

## Official Resources

- [Databricks Academy](https://www.databricks.com/learn/training/home)
- [Databricks Certifications](https://www.databricks.com/learn/certification)
- [Databricks Generative AI Documentation](https://docs.databricks.com/aws/en/generative-ai/)

**Note:** The plan is a learning recommendation, not an official Databricks course sequence or guarantee of passing. Check your Partner Academy catalog for exact titles of supplementary courses and use the current certification exam guide as the authority for tested topics.
