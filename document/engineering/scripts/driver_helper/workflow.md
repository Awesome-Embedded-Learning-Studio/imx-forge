---
title: 驱动开发工作流程
---

# 驱动开发工作流程

> **目标读者**：驱动开发者　　**难度**：🟢 入门到中级
>
> **包含内容**：三个场景的完整流程：新建驱动、日常迭代、调试

```mermaid
flowchart LR
    A["创建驱动<br/>写代码 + DTS"] --> B["日常迭代<br/>改 → 编 → 部署"] --> C["验证"]
    C -- 不对 --> D["排查"]
    D --> B
    C -- 对 --> E["合入"]
```

## 按场景查

- [从零创建新驱动](./workflow/new-driver.md) — `template_creator.sh` 起骨架、写代码、写设备树、第一次编译部署
- [日常开发迭代](./workflow/iteration.md) — 改了代码之后怎么快速重编重部署，`build_driver.sh --fast` 之类
- [调试和排查问题](./workflow/debugging.md) — 板上不对劲时怎么定位，和 [排错手册](./troubleshooting.md) 配合看
- [已知问题与 FAQ](./workflow/faq.md) — 常见疑问和限制

## 相关文档

- [驱动排错手册](./troubleshooting.md)
- [最佳实践](./best_practices.md)
- [driver_helper 架构](./architecture/)
