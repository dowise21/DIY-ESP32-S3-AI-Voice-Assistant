#!/usr/bin/env python3
"""
Giai đoạn 1 (Prototype trên Laptop): Trợ lý Giọng nói Gemini Live API
Mô phỏng chính xác máy trạng thái Half-Duplex Tap-to-Toggle (phím Enter) của ESP32-S3:
  - IDLE       : Khóa Mic tuyệt đối (triệt tiêu vòng lặp hồi âm loa -> mic)
  - LISTENING  : Bấm Enter lần 1 -> Mở Mic stream PCM 16kHz (hỗ trợ Barge-in ngắt lời AI)
  - PROCESSING : Bấm Enter lần 2 -> Khóa Mic + gửi tín hiệu audio_stream_end=True
  - SPEAKING   : Phát luồng PCM 24kHz ra loa, tự về IDLE khi hết câu trả lời
"""

from __future__ import annotations

import asyncio
import enum
import os
import sys
import traceback
from collections import deque

import pyaudio
from dotenv import load_dotenv
from google import genai
from google.genai import types

# ============================================================================
# CẤU HÌNH ÂM THANH & NHÂN CÁCH ĐỒNG BỘ VỚI FIRMWARE ESP32-S3
# ============================================================================
FORMAT = pyaudio.paInt16
CHANNELS = 1
SEND_SAMPLE_RATE = 16000   # Chuẩn đầu vào INMP441 -> Gemini Live API
RECV_SAMPLE_RATE = 24000   # Chuẩn đầu ra Gemini Live API -> MAX98357A
CHUNK_SIZE = 1024          # 1024 mẫu = 64ms ở 16kHz

SYSTEM_INSTRUCTION = (
    "Bạn là một trợ lý robot để bàn tí hon cực kỳ dễ thương, thông minh và lanh lợi. "
    "Hãy luôn xưng 'bé' hoặc 'em', gọi người dùng thân thiện, trả lời bằng tiếng Việt "
    "tự nhiên, giàu cảm xúc và ngắn gọn trong 1 đến 3 câu để trò chuyện giọng nói mượt mà."
)


class AssistantState(enum.Enum):
    IDLE = "IDLE (Mic khoa - Bam Enter de bat dau noi)"
    LISTENING = "LISTENING (Dang thu am 16kHz - Bam Enter khi noi xong)"
    PROCESSING = "PROCESSING (Dang suy nghi...)"
    SPEAKING = "SPEAKING (Be dang tra loi - Bam Enter de ngat loi Barge-in)"


class DesktopLivePrototype:
    def __init__(self, api_key: str, model_name: str, voice_name: str) -> None:
        self.client = genai.Client(
            api_key=api_key,
            http_options={"api_version": "v1beta"},
        )
        self.model_name = model_name
        self.voice_name = voice_name

        self.pya = pyaudio.PyAudio()
        self.state = AssistantState.IDLE
        self.playback_buffer: deque[bytes] = deque()
        self.turn_complete_received = False
        self.drop_stale_audio = False
        self.running = True

    def set_state(self, new_state: AssistantState) -> None:
        if self.state != new_state:
            self.state = new_state
            print(f"\n[TRANG THAI] -> {self.state.value}", flush=True)

    async def capture_mic_loop(self, session: genai.live.AsyncSession) -> None:
        mic_info = self.pya.get_default_input_device_info()
        mic_stream = await asyncio.to_thread(
            self.pya.open,
            format=FORMAT,
            channels=CHANNELS,
            rate=SEND_SAMPLE_RATE,
            input=True,
            input_device_index=int(mic_info["index"]),
            frames_per_buffer=CHUNK_SIZE,
        )

        try:
            while self.running:
                pcm_data = await asyncio.to_thread(
                    mic_stream.read, CHUNK_SIZE, False
                )
                if self.state == AssistantState.LISTENING:
                    self.drop_stale_audio = False
                    await session.send_realtime_input(
                        audio=types.Blob(
                            data=pcm_data,
                            mime_type=f"audio/pcm;rate={SEND_SAMPLE_RATE}",
                        )
                    )
                else:
                    # Half-Duplex: đọc xả bỏ buffer mic nhưng KHÔNG gửi lên server
                    await asyncio.sleep(0.005)
        finally:
            mic_stream.stop_stream()
            mic_stream.close()

    async def receive_server_loop(self, session: genai.live.AsyncSession) -> None:
        while self.running:
            async for response in session.receive():
                server_content = response.server_content
                if server_content is None:
                    continue

                if server_content.interrupted:
                    self.playback_buffer.clear()
                    self.turn_complete_received = True

                model_turn = server_content.model_turn
                if (
                    model_turn
                    and model_turn.parts
                    and not self.drop_stale_audio
                    and self.state != AssistantState.LISTENING
                ):
                    for part in model_turn.parts:
                        if part.inline_data and isinstance(part.inline_data.data, bytes):
                            self.playback_buffer.append(part.inline_data.data)
                            if self.state in (AssistantState.PROCESSING, AssistantState.IDLE):
                                self.turn_complete_received = False
                                self.set_state(AssistantState.SPEAKING)

                if server_content.turn_complete:
                    self.turn_complete_received = True

    async def speaker_playback_loop(self) -> None:
        spk_stream = await asyncio.to_thread(
            self.pya.open,
            format=FORMAT,
            channels=CHANNELS,
            rate=RECV_SAMPLE_RATE,
            output=True,
            frames_per_buffer=CHUNK_SIZE,
        )

        try:
            while self.running:
                if self.playback_buffer and self.state != AssistantState.LISTENING:
                    chunk = self.playback_buffer.popleft()
                    await asyncio.to_thread(spk_stream.write, chunk)
                else:
                    if (
                        self.state == AssistantState.SPEAKING
                        and not self.playback_buffer
                        and self.turn_complete_received
                    ):
                        self.turn_complete_received = False
                        self.set_state(AssistantState.IDLE)
                    await asyncio.sleep(0.01)
        finally:
            spk_stream.stop_stream()
            spk_stream.close()

    async def keyboard_touch_simulator_loop(self, session: genai.live.AsyncSession) -> None:
        print("=================================================================")
        print("  PROTOTYPE TRO LY GIONG NOI GEMINI LIVE (MO PHONG TTP223B)      ")
        print(f"  Model: {self.model_name} | Voice: {self.voice_name}            ")
        print("  - Nhan [Enter] de Chuyen trang thai (Nghe / Ket thuc / Ngat)   ")
        print("  - Go 'q' + [Enter] de Thoat                                    ")
        print("=================================================================")
        self.set_state(AssistantState.IDLE)
        print(f"\n[SAN SANG] -> {self.state.value}", flush=True)

        while self.running:
            line = await asyncio.to_thread(sys.stdin.readline)
            if line.strip().lower() == "q":
                print("\nDang dong phien ket noi...")
                self.running = False
                break

            if self.state == AssistantState.IDLE:
                self.turn_complete_received = False
                self.set_state(AssistantState.LISTENING)

            elif self.state == AssistantState.LISTENING:
                self.set_state(AssistantState.PROCESSING)
                await session.send_realtime_input(audio_stream_end=True)

            elif self.state in (AssistantState.SPEAKING, AssistantState.PROCESSING):
                # Barge-in: xóa sạch hàng đợi loa ngay lập tức và chuyển sang nghe câu mới
                print("[BARGE-IN] Da xoa hang doi loa de nghe luot moi!", flush=True)
                self.drop_stale_audio = True
                self.playback_buffer.clear()
                self.turn_complete_received = False
                self.set_state(AssistantState.LISTENING)

    async def run(self) -> None:
        live_config = types.LiveConnectConfig(
            response_modalities=["AUDIO"],
            speech_config=types.SpeechConfig(
                voice_config=types.VoiceConfig(
                    prebuilt_voice_config=types.PrebuiltVoiceConfig(
                        voice_name=self.voice_name
                    )
                )
            ),
            system_instruction=types.Content(
                parts=[types.Part.from_text(text=SYSTEM_INSTRUCTION)]
            ),
        )

        try:
            async with self.client.aio.live.connect(
                model=self.model_name, config=live_config
            ) as session:
                tasks = [
                    asyncio.create_task(self.capture_mic_loop(session)),
                    asyncio.create_task(self.receive_server_loop(session)),
                    asyncio.create_task(self.speaker_playback_loop()),
                    asyncio.create_task(self.keyboard_touch_simulator_loop(session)),
                ]
                _, pending = await asyncio.wait(
                    tasks, return_when=asyncio.FIRST_COMPLETED
                )
                for task in pending:
                    task.cancel()
        finally:
            self.pya.terminate()


def main() -> None:
    load_dotenv()
    api_key = os.getenv("GEMINI_API_KEY", "").strip()
    if not api_key or api_key == "YOUR_GEMINI_API_KEY_HERE":
        print(
            "LOI: Chua cau hinh GEMINI_API_KEY!\n"
            "Hay sao chep `python_prototype/.env.example` thanh `python_prototype/.env` "
            "va dien khoa API tu Google AI Studio."
        )
        sys.exit(1)

    model_name = os.getenv("GEMINI_LIVE_MODEL", "gemini-3.8-live").strip()
    voice_name = os.getenv("GEMINI_VOICE", "Leda").strip()

    app = DesktopLivePrototype(
        api_key=api_key,
        model_name=model_name,
        voice_name=voice_name,
    )
    try:
        asyncio.run(app.run())
    except KeyboardInterrupt:
        print("\nDa thoat chuong trinh.")
    except Exception:
        traceback.print_exc()


if __name__ == "__main__":
    main()
