# Requirement Changes: {{change-name}}

> Put domain-specific requirement changes in separate files under `specs/<domain>/spec.md` where practical.
> Requirements use permanent IDs from the project-wide sequence: SWR-XXX.
> Do not reuse IDs or renumber existing requirements.

## ADDED Requirements

### SWR-XXX — Short requirement title
The software shall <single, measurable behavior>.

- **Rationale:** <optional>
- **Verification:** UT / IT / SVT / INS / ANA
- **Acceptance criteria:**
  - <measurable pass condition>
- **Traceability:** <test IDs, or TBD until test-plan is created>

## MODIFIED Requirements

### SWR-XXX — Short requirement title
<Write the complete updated requirement text, not just a diff.>

- **Change rationale:**
- **Verification:**
- **Acceptance criteria:**
- **Traceability:**

## REMOVED Requirements

### SWR-XXX — Short requirement title
- **Reason for removal:**
- **Impact / migration:**

## Requirement quality checklist
- [ ] Each requirement is atomic and unambiguous.
- [ ] Each uses SHALL for mandatory behavior.
- [ ] Each can be objectively verified.
- [ ] Verification method and acceptance criteria are defined.
- [ ] IDs are unique and permanent.
- [ ] Tests are linked, or a justified non-test verification method is identified.