# AI usage

ChatGPT/Codex was used throughout development to explain the assignment,
plan the modules, draft and revise C implementation, write unit and replay
tests, calculate expected outputs, interpret compiler output, and prepare
SPEC.md and the state-machine drawing. Its assistance included sensor
conversion, the table-driven FSM, status packing, reading storage, event
history, scenario integration, and the state-duration report.

The supplied iom361_r4.c and iom361_r4.h are used unchanged. My HW1 bits
library was copied into the project. My HW6 scenario parser was reused,
and the replay loop was adapted for this device. My HW7 dynamic stack and
HW8 binary search tree were supplied as references and adapted to event
records and humidity-keyed reading records respectively.

One mistake: early scaffolding advice suggested placeholder function
implementations before checking the exact HW2 instructions. On reviewing
the HW2 document, that stage required module stubs without function
implementations. The stubs were corrected to include their own headers;
working functions were added at the later implementation stages.

PowerShell and Python were used to inspect files, calculate expected
scenario results, and draw the state diagram. The assistant could not run
the Ubuntu compiler from its Windows environment. Compilation and runtime
checks were therefore run in my Ubuntu terminal with make and make test;
I shared the results for review. Calculated expected outputs are separate
from those compiler and sanitizer checks. The completed Ubuntu test run
reported 75 passed and 0 failed, including the required scenario checks.
A build and test from a fresh clone is a separate final verification step.

AI assistance does not replace my responsibility to review the code and
prepare to explain and modify it during the individual final exam.
