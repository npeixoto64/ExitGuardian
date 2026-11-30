"""Check production I2C divider packing with SDCC constant-vector assembly."""

import re
from pathlib import Path


def verify_i2c_packing(compiler, flags, output, run, source):
    matches = re.findall(r"I2Cx->CCRH\s*=\s*([^;]+);", source.read_text(encoding="latin1"))
    expressions = [expression for expression in matches if "result" in expression]
    if len(expressions) != 1:
        raise ValueError("Expected one production I2C divider packing expression")
    expression = expressions[0]
    vectors = [(divisor, mode) for divisor in (4, 80, 255, 256, 257, 800, 4095)
               for mode in (0, 0x80, 0xC0)]

    def compile_vectors(name, calculation):
        fixture = output / (name + ".c")
        fixture.write_text(
            '#include "stm8l15x.h"\nvolatile uint8_t packed_high;\n'
            + "\n".join(
                f"void vector_{index}(void) {{ uint32_t result = {divisor}UL; "
                f"uint8_t tmpccrh = {mode}; packed_high = {calculation}; }}"
                for index, (divisor, mode) in enumerate(vectors)) + "\n")
        run(name, [compiler, *flags, "-c", fixture, "-o", output / (name + ".rel")])
        assembly = (output / (name + ".asm")).read_text()
        results = []
        for index, (divisor, mode) in enumerate(vectors):
            body = assembly.split(f"_vector_{index}:", 1)[1]
            body = re.split(r"^_vector_", body, maxsplit=1, flags=re.M)[0]
            code = "\n".join(line.split(";", 1)[0] for line in body.splitlines())
            literal = re.search(r"mov\s+_packed_high(?:\+0)?,\s*#0x([0-9a-f]+)", code)
            if literal:
                actual = int(literal.group(1), 16)
            elif re.search(r"clr\s+_packed_high(?:\+0)?\s*$", code, re.M):
                actual = 0
            else:
                raise ValueError(f"Unrecognized SDCC constant-store sequence: {name}/{index}")
            expected = divisor // 256 | mode
            results.append({"divisor": divisor, "mode": mode,
                            "expected_high": expected, "actual_high": actual})
        return results

    positive = compile_vectors("i2c-packing", expression)
    if any(row["expected_high"] != row["actual_high"] for row in positive):
        raise ValueError("Production I2C high-divider regression")
    negative = compile_vectors(
        "i2c-packing-original-negative",
        "(uint8_t)((((uint8_t)result >> 8) & I2C_CCRH_CCR) | tmpccrh)")
    if not any(row["expected_high"] != row["actual_high"] for row in negative):
        raise ValueError("I2C regression failed to detect original truncation")
    return {"result": "PASS", "production_expression": expression,
            "vectors": positive, "original_defect_detected": True,
            "scope": "SDCC constant packing and production assembly; no physical I2C execution"}