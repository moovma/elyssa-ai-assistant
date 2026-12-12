# Elyssa AI Assistant

Ask questions in the Arduino Serial Monitor, and **Elyssa** (Moovma's ESP32-S3 board) answers.
It uses Google's Gemini AI with Google Search, so answers can include fresh information,
like Google's AI Mode. **Free**: no credit card, about 500 questions per day.

```
You: what is the tallest building in the world?
Elyssa is thinking...

Elyssa: The tallest building is the Burj Khalifa in Dubai, 828 m high...

You: and when was it built?
```

## What you need
- An **Elyssa** board and a USB-C cable
- Wi-Fi with internet
- A free **Gemini API key**: https://aistudio.google.com/apikey (sign in with Google, "Create API key")

## Steps
1. Arduino IDE: install the Moovma boards, choose **Tools > Board > Moovma > Elyssa**.
2. Install the library **ArduinoJson** (Sketch > Include Library > Manage Libraries).
3. Open `elyssa_ai_assistant/elyssa_ai_assistant.ino` and **Upload**.
4. Open the **Serial Monitor**: 115200 baud, line ending **Newline**.
5. Type your Wi-Fi name, Wi-Fi password and API key when asked. They are saved on Elyssa.
6. Ask anything.

LED: blue = thinking, green = ready, red = problem.

| Command | What it does |
|---|---|
| `/new` | start a new conversation |
| `/setup` | enter Wi-Fi and key again |
| `/help` | list the commands |

## How it works
1. Elyssa joins your Wi-Fi.
2. Your question goes over an encrypted HTTPS connection to the Gemini Interactions API, with
   Google Search turned on.
3. Google sends back the answer as JSON; Elyssa prints the text.
4. Google keeps the conversation: Elyssa only sends the id of the last answer, so follow-up
   questions work without using Elyssa's memory.

Every line of the sketch is explained in its comments.

## Good to know
- **Free tier limits**: when you reach the daily limit, Elyssa says so; it works again the next day.
- **Privacy**: on the free tier, Google may use your questions to improve its products. Don't type private information.
- **Your key** is stored only on your board. Don't share it or put it in code you publish.
- More intelligence, no Google Search: set `MODEL` to `gemini-3.8-flash` and `USE_GOOGLE_SEARCH` to `false`.

## Ideas to go further
- Show answers on a small OLED screen
- Ask by voice with a microphone, answer with a speaker
- Press the BOOT button to ask a preset question (weather, news)

## License
MIT, see [LICENSE](LICENSE). Made with Elyssa by Moovma.
