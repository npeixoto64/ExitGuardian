# Application interfaces

Public portable C APIs belong here; implementation-private details stay in
`src/app/`. Use standard fixed-width types rather than assuming host and STM8
integers have identical widths. Callers must initialize state before use.