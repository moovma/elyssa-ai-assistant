# Elyssa AI Assistant

Talk to **Elyssa**, Moovma's ESP32-S3 board, in the Arduino Serial Monitor. She answers in her own
cheerful voice, can look things up on the internet, and remembers what you teach her.
**Free**: no credit card. Google's free tier currently allows about 20 questions per day (see "Good to know").

```
You: who are you?
Elyssa: Hi! I'm Elyssa, a little smart board made by Moovma in Tunisia. I love science and
electronics. What would you like to know?

You: /teach Bejaoui Hamza is my father, he created me
Elyssa: Got it, I will remember that!

You: who is your father?
Elyssa: My father is Bejaoui Hamza, he created me!
```

![Elyssa answering in the Arduino Serial Monitor](docs/images/serial_monitor_chat.jpg)

**Real answers** (recorded with `tools/demo.py`):

![Elyssa's real answers](docs/images/demo_answers.png)

## ⬇️ Download

**[Click here to download the project (ZIP)](https://github.com/moovma/elyssa-ai-assistant/archive/refs/heads/main.zip)**

Unzip it. Inside you'll find the folder `elyssa_ai_assistant` with the file `elyssa_ai_assistant.ino`.
Keep the file inside that folder: Arduino needs the folder and the file to have the same name.

## What you need
- An **Elyssa** board and a USB-C cable
- Wi-Fi with internet
- The **Arduino IDE** (free): https://www.arduino.cc/en/software
- A free **Gemini API key** (see step 5)

## Steps (10 minutes, first time)

1. **Install the Elyssa board** in the Arduino IDE (once): Tools > Board > Boards Manager,
   search **Moovma**, Install. (If it is not listed, add Moovma's board URL in File > Preferences >
   *Additional boards manager URLs* first.)
2. **Install the library ArduinoJson**: Sketch > Include Library > Manage Libraries, search
   `ArduinoJson`, Install.
3. **Open the sketch**: File > Open > `elyssa_ai_assistant/elyssa_ai_assistant.ino`.

   ![The sketch open in the Arduino IDE](docs/images/arduino_ide_sketch.jpg)

4. **Choose the board and port**: Tools > Board > Moovma > **Elyssa**, Tools > Port > the COM
   port of your Elyssa. Click **Upload** (the arrow button).
5. **Get your free key**: go to https://aistudio.google.com/apikey, sign in with Google,
   click **Create API key** and copy it.
6. **Open the Serial Monitor** (magnifier button, top right): **115200 baud**, line ending
   **New Line**. Press RESET on Elyssa.
7. Type your **Wi-Fi name**, **Wi-Fi password** and **API key** when she asks. They are saved
   on Elyssa: she asks only once.
8. **Talk to her!**

LED: blue **breathing** = thinking, pink **flickering with each letter** = talking, green = ready, red = problem.

## Commands

| Command | What it does |
|---|---|
| `/teach <fact>` | teach Elyssa something she remembers forever (even after power off) |
| `/memory` | list what she was taught |
| `/forget 2` | forget fact number 2 (`/forget all` forgets everything) |
| `/new` | start a new conversation |
| `/setup` | enter Wi-Fi and key again |
| `/help` | list the commands |

Examples of things to teach:
```
/teach Bejaoui Hamza is my father, he created me
/teach I live in the Moovma lab in Tunis
/teach My best friend is the Elyssa drone
```

## Demo script
`tools/demo.py` asks Elyssa a list of questions over USB and prints her answers (handy to test her
or show her off). Close the Serial Monitor first, then:
```
pip install pyserial
python tools/demo.py COM27
python tools/demo.py COM27 my_questions.txt
```
Each question uses one of your free daily questions.

## Change her personality
Open the sketch and edit the text `PERSONALITY` near the top. It describes who Elyssa is and
how she talks. Change it, upload, and she becomes a different character.

## How it works
1. Elyssa joins your Wi-Fi.
2. Your question goes over an encrypted HTTPS connection to Google's Gemini AI (free tier),
   with Google Search turned on, together with Elyssa's personality and what you taught her.
3. The answer comes back as JSON; Elyssa prints the text.
4. The conversation is kept on the server: Elyssa only sends the id of the last answer, so
   follow-up questions work without using her small memory.

Every line of the sketch is explained in its comments.

## Good to know
- **Under the hood**, Elyssa's brain is Google's Gemini AI. The personality makes it talk as
  Elyssa, but if someone sincerely asks, she says she is an AI.
- **Free tier limits**: Google allows about 20 questions per day per key on the free tier (it changes; check https://ai.dev/rate-limit). When you reach it, Elyssa says so and works again later.
- **Privacy**: on the free tier, Google may use your questions to improve its products. Don't
  type private information.
- **Your key** is stored only on your board. Don't share it or put it in code you publish.

## Ideas to go further
- Show answers on a small OLED screen
- Ask by voice with a microphone, answer with a speaker
- Press the BOOT button to ask a preset question (weather, news)

## License
MIT, see [LICENSE](LICENSE). Made with Elyssa by Moovma.
