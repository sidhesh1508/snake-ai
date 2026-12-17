---
name: audit
description: Final audit of the whole repository
disable-model-invocation: true
context: fork
agent: spec-auditor
background: false
---
Audit the entire repository against Project_Spec.md, including every Section 9
checklist item. End with remaining work ordered by Section 7 marks at risk.