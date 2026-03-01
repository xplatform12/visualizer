# Documentation Guide

## Status

- Status: `Active`
- Role: `Documentation policy`

This document explains how we write, organize, and maintain documentation in this project.

---

## Goals

- Make it clear where the source of truth lives
- Avoid duplicated or outdated documentation
- Keep active and archived docs clearly separated
- Keep documentation simple and maintainable

---

## Document Types

Every Markdown file should clearly state what type of document it is.

Use one of the following:

- **Documentation policy**  
  Standards for how documentation should be written, organized, and maintained.

- **Primary runbook**  
  Main entry point for a system, service, or area (usually a `README.md`).

- **Runbook**  
  Step-by-step instructions or troubleshooting guide.

- **Reference**  
  Snapshot of configuration, versions, dependencies, or environment details.

- **Architecture**  
  System design, structure, and key technical decisions.

- **Proposal**  
  Planned changes or recommendations (may not reflect current state).

- **Incident note**  
  Record of a problem, root cause, and fix.

- **Archived / Historical**  
  Old or deprecated documentation kept for reference.

---

## Required Header Section

Every Markdown file must include this near the top:

```md
## Status

- Status: `Active` or `Archived / Historical`
- Role: `<one of the document types listed in "Document Types">`
```

Optional but recommended:

- `Last validated: YYYY-MM-DD`
- `Owner:` team or role responsible
- `Source of truth scope:` what this document owns

---

## README Guidelines

### Root README.md

Should include:

- High-level overview
- Links to major areas
- Links to primary runbooks

Should NOT include:

- Detailed procedures
- Deep configuration details
- Large duplicated sections from other docs

---

### Area README.md

Each major area or service should have a `README.md` that:

- Acts as the **Primary runbook**
- Explains what the area does
- Links to deeper runbooks or reference docs

---

## Where to Make Updates

Always update the most specific document first.

Examples:

- Config change → Update the relevant runbook  
- Version update → Update the reference document  
- Design change → Update the architecture document  
- Production issue → Create an incident note  

Only update the root README if navigation or structure changes.

---

## Naming Conventions

- Use `README.md` for folder landing pages
- Use `kebab-case.md` for other documents
- Keep names short and descriptive:
  - `deployment-runbook.md`
  - `api-reference.md`
  - `incident-2026-02-01-login-failure.md`

---

## Basic Documentation Rules

- Use clear, simple language
- Use UTC dates when recording validation or incidents
- Do NOT store secrets, passwords, or tokens in documentation
- If something changes, update the documentation in the same pull request when possible
- For every push to `origin`, add/update an entry in `docs/release-notes.md` in the same change
- Keep new operations-owned files under `/hosting` by default
- Only place files outside `/hosting` when there is a clear technical or project requirement, and document that reason in the related change

---

## Archive Rules

- Clearly mark archived files in the `Status` section
- Do not mix active and archived procedures
- Keep old docs for reference, but do not treat them as current guidance

---

## Simple Templates

### Active Document Template

```md
# <Title>

## Status

- Status: `Active`
- Role: `<Documentation policy | Primary runbook | Runbook | Reference | Architecture | Proposal | Incident note>`
- Last validated: `<YYYY-MM-DD>`
```

---

### Incident Template

```md
# Incident: <Short Title>

## Status

- Status: `Active`
- Role: `Incident note`

## Summary

## Root Cause

## Fix

## Validation (UTC)
```

---

### Archived Document Template

```md
# <Title>

## Status

- Status: `Archived / Historical`
- Role: `Archived / Historical`
```

---

Keep documentation practical. If it doesn’t help someone operate, troubleshoot, or understand the system, simplify it.
