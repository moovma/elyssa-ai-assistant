"""
Elyssa demo: asks Elyssa a list of questions over USB and prints her answers.

Use it to test her after an upload, or to show her to friends without typing.
Close the Arduino Serial Monitor first (only one program can use the port).

    pip install pyserial
    python tools/demo.py COM27            (Windows; on Linux/Mac: /dev/ttyACM0)
    python tools/demo.py COM27 my.txt     (your own questions, one per line)

Each question waits until Elyssa prints "You:" again (her answer is complete).
"""
import sys
import time

import serial

QUESTIONS = [
    "who are you?",
    "who created you?",
    "what is moovma?",
    "what sensors do you have?",
    "which pins is your RGB LED on?",
    "what projects can I make with you?",
    "chkoun 3malek?",
    "qui es-tu ?",
    "what is the weather in Tunis today?",
]


def read_until_prompt(port, timeout=90):
    """Read what Elyssa prints until she shows 'You: ' (ready for the next question)."""
    text, start = "", time.time()
    while time.time() - start < timeout:
        chunk = port.read(port.in_waiting or 1).decode("utf-8", errors="replace")
        if chunk:
            text += chunk
            print(chunk, end="", flush=True)
            if text.rstrip().endswith("You:"):
                return text
    print("\n[demo] no prompt after %d s" % timeout)
    return text


def main():
    if len(sys.argv) < 2:
        print(__doc__)
        return
    questions = QUESTIONS
    if len(sys.argv) > 2:
        with open(sys.argv[2], encoding="utf-8") as f:
            questions = [line.strip() for line in f if line.strip()]

    with serial.Serial(sys.argv[1], 115200, timeout=0.2) as port:
        port.write(b"\n")                # wake her up: she answers with a new "You:" prompt
        read_until_prompt(port, timeout=30)
        for q in questions:
            port.write((q + "\n").encode("utf-8"))
            read_until_prompt(port)
            time.sleep(1)                # be gentle with the free tier


if __name__ == "__main__":
    main()
