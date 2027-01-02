# Design: {{change-name}}

## Overview
Describe the solution and its major components.

## Architecture / module changes
| Module | Responsibility | Change |
|---|---|---|
| | | |

## Diagrams
Create only diagrams relevant to this change, such as architecture, sequence, or state-machine diagrams. Store self-contained PlantUML sources in diagrams/*.puml alongside this design, using @startuml and @enduml without remote includes. Keep them consistent with the written design.

List each source using a relative Markdown link, for example [Architecture](diagrams/architecture.puml), and identify its purpose and relevant requirements. If no diagrams are needed, explain why instead of adding placeholder files or links.

| Diagram source | Purpose | SWR IDs |
|---|---|---|
| | | |

Sources remain with the archived change and are not consolidated by spec synchronization. Rendering is optional; generated images belong under build/. Report syntax validation or rendering only when executed.

## Interfaces
Describe APIs, data structures, signals, commands, and module dependencies.

## Hardware dependencies
| Peripheral / hardware | Usage | Host-test strategy |
|---|---|---|
| GPIO | | Mock / fake / not applicable |
| UART | | |
| Timer | | |
| Interrupts | | |

## Timing and concurrency
- Timing constraints:
- Interrupt interactions:
- Critical sections:
- State transitions:

## Resource impact
- Flash:
- RAM:
- CPU:
- Power:

## Error handling
Describe failure modes, recovery, and safe states.

## Testability
Explain how application logic is separated from hardware and how dependencies are injected, faked, mocked, or stubbed.

## Alternatives considered
-