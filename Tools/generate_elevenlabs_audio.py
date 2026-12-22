import os
import sys
import tempfile

from dotenv import load_dotenv
from elevenlabs import ElevenLabs


OUTPUT_FORMAT = "wav_22050"
MODEL_ID = "eleven_text_to_sound_v3"

SOUNDS = [
    {
        "filename": "AMB_Forest_Spores.wav",
        "duration": 20,
        "loop": True,
        "prompt": (
            "Seamless looping ambience for a calm magical forest garden at night: soft breeze through leaves, "
            "subtle tiny insects, a few gentle bioluminescent spore chimes far away. Even volume, no music, "
            "no voices, no abrupt start or end."
        ),
    },
    {
        "filename": "SFX_Build_Seed.wav",
        "duration": 0.7,
        "loop": False,
        "prompt": "A quick satisfying seed planted in soft soil, small earthy tap followed by a crisp leaf sprout rustle. No voice, no music.",
    },
    {
        "filename": "SFX_Build_Spore.wav",
        "duration": 0.8,
        "loop": False,
        "prompt": "A short magical spore structure placed, airy puff, delicate fungal shimmer and a soft woody click. No voice, no music.",
    },
    {
        "filename": "SFX_Merge_Seeds.wav",
        "duration": 1.2,
        "loop": False,
        "prompt": "Two small magical seeds combine into a stronger plant: gentle rising organic shimmer, tiny crystalline chime, soft leafy bloom. No voice, no music.",
    },
    {
        "filename": "SFX_Attack_Seed_Projectile.wav",
        "duration": 0.6,
        "loop": False,
        "prompt": "A fast seed pod projectile launches from a fantasy plant turret with a dry woody snap and airy whoosh. No voice, no music.",
    },
    {
        "filename": "SFX_Attack_Spore_Pulse.wav",
        "duration": 0.8,
        "loop": False,
        "prompt": "A fantasy fungus tower releases a compact spore pulse: soft low magical thump, airy burst, fine sparkling spores. No voice, no music.",
    },
    {
        "filename": "SFX_Hit_Organic.wav",
        "duration": 0.5,
        "loop": False,
        "prompt": "A light impact on a small fantasy creature, muted organic thud with a brief leaf rustle. Non-violent cartoon game sound, no voice, no music.",
    },
    {
        "filename": "SFX_Hit_Heavy.wav",
        "duration": 0.7,
        "loop": False,
        "prompt": "A heavier fantasy game hit, rounded low thump with a short wooden crack and a tiny magical sparkle. Non-violent, no voice, no music.",
    },
    {
        "filename": "SFX_Wave_Start.wav",
        "duration": 1.4,
        "loop": False,
        "prompt": "A short friendly fantasy tower-defense wave-start cue: two warm wooden knocks, a bright seedling chime, and a soft airy swell. No speech, no music.",
    },
    {
        "filename": "SFX_Creep_Leak.wav",
        "duration": 0.8,
        "loop": False,
        "prompt": "A small fantasy creature slips past a defense, quick light footsteps fading into a soft airy puff. No voice, no music.",
    },
]


def generate(client, sound, output_dir):
    destination = os.path.join(output_dir, sound["filename"])
    descriptor, temporary_path = tempfile.mkstemp(prefix=".audio-", suffix=".tmp", dir=output_dir)
    try:
        with os.fdopen(descriptor, "wb") as audio_file:
            audio = client.text_to_sound_effects.convert(
                text=sound["prompt"],
                model_id=MODEL_ID,
                duration_seconds=sound["duration"],
                prompt_influence=0.55,
                loop=sound["loop"],
                output_format=OUTPUT_FORMAT,
            )
            for chunk in audio:
                audio_file.write(chunk)

        with open(temporary_path, "rb") as audio_file:
            audio_file.seek(0, os.SEEK_END)
            audio_size = audio_file.tell()
            audio_file.seek(0)
            if audio_size < 1024 or audio_file.read(4) != b"RIFF":
                raise RuntimeError(f"ElevenLabs returned an invalid WAV for {sound['filename']}")

        os.replace(temporary_path, destination)
    finally:
        if os.path.exists(temporary_path):
            os.remove(temporary_path)

    print(f"Generated {sound['filename']} ({audio_size} bytes)")


def main():
    project_dir = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    load_dotenv(os.path.join(project_dir, ".env"))

    api_key = os.environ.get("ELEVENLABS_API_KEY")
    if not api_key:
        raise RuntimeError("ELEVENLABS_API_KEY is not available in the project .env or process environment.")

    client = ElevenLabs(api_key=api_key)
    output_dir = os.path.join(project_dir, "Content", "Audio", "Generated")
    os.makedirs(output_dir, exist_ok=True)

    for sound in SOUNDS:
        generate(client, sound, output_dir)

    print(f"Generated {len(SOUNDS)} audio files in {output_dir}")


if __name__ == "__main__":
    try:
        main()
    except Exception as error:
        print(str(error), file=sys.stderr)
        sys.exit(1)
