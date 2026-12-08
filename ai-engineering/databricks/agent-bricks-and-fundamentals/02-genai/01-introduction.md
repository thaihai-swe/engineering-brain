---
status: learning
tags: [ai-engineering, databricks, agent-bricks-and-fundamentals]
updated: 2026-12
---

# 1. Introduction to Generative AI

## Definition
**Generative AI** is the branch of artificial intelligence that creates new content: text, images, audio, video, code, and synthetic data. It sits at the innermost layer of a nested field: AI contains machine learning, which contains deep learning, which contains generative AI.

> **Key idea:** Generative AI creates new content, while predictive AI classifies or forecasts existing data.

![Generative AI definition](assets/01-introduction/image.png)

## Use Cases

One underlying capability, generating content from learned patterns, produces several output types. Early generative models were often separate and single-purpose. Current frontier models are multimodal by default: one model reads an image, answers in text, writes code, and can produce audio or video in a single session. These outputs are also the raw material that agents reason over and act on, which is where the later lectures pick up.

![Generative AI use cases](assets/01-introduction/image-1.png)

![Multimodal generative AI outputs](assets/01-introduction/image-2.png)

# 2. How LLMs Work

## LLMs and Foundation Models

A large language model is trained on massive text datasets to process and generate language. A foundation model is a broad, pretrained model adaptable to many tasks. Both are built on deep neural networks, chiefly the Transformer, and both are served on Databricks through Databricks AI.

![LLMs and foundation models](assets/01-introduction/image-3.png)

## From text to output

![From text input to model output](assets/01-introduction/image-4.png)

## Choosing a Model

No model is best for every job. The choice turns on four criteria: privacy, quality, cost, and latency.

![Model selection criteria](assets/01-introduction/image-5.png)

# 3. Building AI Systems with Data

## Context Engineering: The Primary Discipline

You can adapt a model in two ways: change what it sees, or change its weights. **Context engineering** does the first: assemble the right instructions and knowledge so the model works accurately, without training. It needs no GPUs and no training data, so it is where most enterprise AI work lands. Training the model is the rare exception, covered in E4.

![Adapting models to data](assets/01-introduction/image-6.png)

### Context Engineering Stack

![Context engineering stack](assets/01-introduction/image-7.png)

## Retrieval Augmented Generation (RAG)

**RAG** is the most common enterprise pattern because it is the highest-leverage form of context engineering. Retrieval-augmented generation gives a model access to your current, external knowledge at query time. Rather than retraining, you retrieve relevant information and add it to the prompt. This keeps answers current and reduces **hallucination**, the tendency of a model to produce confident, fluent text that is factually wrong because it predicts likely tokens rather than looking facts up.

![Retrieval-augmented generation](assets/01-introduction/image-8.png)

## When Context Isn't Enough: Model Customization

Sometimes context is not enough, and the model itself must change. **Fine-tuning** adapts a base model on a small, domain-specific dataset. **Pre-training** builds one from scratch and is reserved for organizations creating foundational intellectual property, such as a biomedical model. Both are rare.

![Model customization](assets/01-introduction/image-9.png)

# 4. From Models to Agents

**Retrieval** is not the destination; it is the foundation for something larger. An agent extends the retrieval pattern into a system that reasons and acts.

## Agents: The Evolution Beyond RAG

RAG grounds a model in your data with one fixed step: retrieve, then generate. An agent makes that step a decision. It reasons about what it needs, calls a tool, observes the result, and repeats until the task is done. This is where the field is heading, and where the next lectures pick up.

![Agent reasoning and action loop](assets/01-introduction/image-10.png)

# Conclusion

- **Generative AI creates; predictive AI classifies:** Generative AI produces new content and learns its own representations from raw data. It is a distinct capability class that adds to, rather than replaces, the predictive ML you already run.
- **Value shows up in real workflows:** Customer service, document intelligence, content, and developer productivity are all delivering quantified results today, as the customer examples throughout this lecture show.
- **An LLM predicts tokens; it does not look things up:** Text becomes tokens and then embeddings. The Transformer weighs each token in the context of the others, and the model generates one token at a time. It has no facts unless you supply them.
- **Two model families, one decision framework:** Proprietary API models and open-weight models each have a place. Choose based on privacy, quality, cost, and latency, and remember that your data, not the model, is the durable advantage.
- **Context engineering is the primary discipline:** For almost every team, adapting AI means controlling what the model sees, not training it. Assemble the right instructions, retrieval, memory, tool outputs, and governance. RAG is the highest-leverage piece, and real applications combine these into multi-step workflows. Model customization (fine-tuning and pre-training) is the rare exception, used when changing what the model sees is not enough.
- **The frontier is agents, and this is their foundation:** An agent chains reasoning, action, and observation in a loop that extends RAG rather than replacing it. The discipline shifts from prompt engineering to context engineering: the architecture of everything the model sees. Everything in this lecture is the foundation an agent stands on.
