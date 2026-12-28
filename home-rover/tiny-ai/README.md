# HOME ROVER Tiny AI Engine v1.0

Target: Fullhan FH8616, ARMv6L, Linux 4.9 / uClibc, Vietnamese command domain.

## Model decision

**v1 baseline: deterministic Vietnamese phrase/keyword intent classifier in C99.**
This is deliberately not described as an LLM or neural network. It is the safest baseline for a camera SoC with 64 MiB physical RAM and an already-running camera stack.

**v1.1 candidate: compact character n-gram linear classifier, int8 weights.**
Train offline on a Vietnamese command corpus, export a fixed vocabulary/hash table and int8 class weights. Inference can be implemented in C without Python, TensorFlow Lite, NEON, or a large runtime. Evaluate against the baseline before deployment.

**Not selected for FH8616 initially:** general-purpose LLM, full Vietnamese ASR, standard TensorFlow Lite runtime, CMSIS-NN. CMSIS-NN targets Cortex-M optimized kernels; it is not an ARMv6 Linux drop-in. TFLite Micro is a possible later port, but current supported/tested ecosystems do not establish compatibility with this exact ARM1176-class Linux target.

Audio front-end is separate. The existing DS-CNN keyword-spotting experiment is not a full Vietnamese ASR engine. Start with a small fixed command vocabulary or cloud ASR when online.

## Runtime contract

Input: normalized ASCII command text / intent tokens. The v1 C baseline does not transliterate accented Vietnamese UTF-8. Offline speech must map a restricted Vietnamese vocabulary to command IDs before this classifier; cloud ASR text needs a Vietnamese normalization adapter before calling it.
Output: JSON object with intent, confidence-like rule score, entity slots, and requires_confirmation.
The output is a proposal only. Safety Manager must independently validate every action.

Initial intents:
- ROBOT_STOP
- ROBOT_MOVE
- CAMERA_PAN
- CAMERA_HOME
- VISION_FIND
- VISION_DETECT_PERSON
- HOME_STATUS
- UNKNOWN

## Build / benchmark

On a Linux host:
    make
    ./tiny_ai_bench --iterations 20000

On FH8616, use the target's own compiler if available:
    cc -Os -std=c99 -Wall -Wextra -o tiny_ai_bench tiny_ai_bench.c
    ./tiny_ai_bench --iterations 5000

If the camera firmware compiler lacks clock_gettime or getrusage, build with the provided fallback compile flags documented in the source. Do not install packages or replace system libraries on the camera merely to run this benchmark.

## Benchmark protocol

1. Record idle /proc/meminfo, /proc/<apollo-pid>/status, and free output.
2. Run 5,000 and 20,000 inference iterations.
3. Record elapsed time, average and p50/p95/p99 per utterance, process peak RSS where available.
4. Repeat with RTSP streaming active and camera idle.
5. Abort if camera streaming/recording stability degrades or free memory approaches the device's normal operating floor.
6. Compare accuracy on a held-out Vietnamese corpus; latency alone is not a model acceptance criterion.

The benchmark reports host/target measurements. Do not treat host numbers as FH8616 numbers.

## Safety rules

- STOP is always handled locally and has highest priority.
- A failed parse maps to UNKNOWN, never to a guessed motion command.
- No LLM/cloud response calls GPIO or motor functions directly.
- No automatic motion until motor driver, GPIO mapping, limits, and emergency-stop path have been physically validated.
- Vision uncertainty, stale camera frame, lost connection, and watchdog timeout must fail closed.

## Status

The included C benchmark is a baseline classifier microbenchmark, not a trained ML model. Hardware performance and Vietnamese accuracy must be measured on the actual FH8616 before enabling any actuator.
