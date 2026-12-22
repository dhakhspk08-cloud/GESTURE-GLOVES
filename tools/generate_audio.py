"""
Generate the phrase audio files for the DFPlayer SD card.

Usage:
    pip install gTTS
    python tools/generate_audio.py              # English
    python tools/generate_audio.py --lang ta    # Tamil (phrases below must be translated first)

Output: sd_card/mp3/0001.mp3 ... 0016.mp3
Copy the whole 'mp3' folder to the ROOT of a FAT32-formatted SD card.
Keep the order identical to src/gesture_glove/gestures.h
"""
import argparse, os
from gtts import gTTS

# Mode A (0001-0008), then Mode B (0009-0016)
PHRASES = [
    "Hello", "Yes", "Good", "Thank you", "I need help", "Water", "Washroom", "I love you",
    "Goodbye", "No", "Not good", "Please", "Stop", "Food", "Medicine", "Call my family",
]

parser = argparse.ArgumentParser()
parser.add_argument("--lang", default="en")
args = parser.parse_args()

out_dir = os.path.join(os.path.dirname(__file__), "..", "sd_card", "mp3")
os.makedirs(out_dir, exist_ok=True)

for i, text in enumerate(PHRASES, start=1):
    path = os.path.join(out_dir, f"{i:04d}.mp3")
    gTTS(text=text, lang=args.lang).save(path)
    print(f"Saved {path}  ->  {text}")
