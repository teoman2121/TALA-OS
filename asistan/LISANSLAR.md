# Kullanılan açık kaynak parçalar

TALA-OS Sesli Asistan'ın arayüzünü ve sunucusunu TALA-OS yazdı. Yapay zekâ modellerini TALA-OS eğitmedi; aşağıdaki projelerin değiştirilmemiş dosyaları kullanılır.

| Parça | Ne yapar | Kaynak | Lisans |
|---|---|---|---|
| Qwen3-4B (Q4_K_M) | Yanıtları üretir | [Qwen/Qwen3-4B-GGUF](https://huggingface.co/Qwen/Qwen3-4B-GGUF), Copyright 2024 Alibaba Cloud | Apache 2.0 |
| llama.cpp | Modeli çalıştırır | [ggml-org/llama.cpp](https://github.com/ggml-org/llama.cpp) | MIT |
| whisper.cpp ve Whisper small | Konuşmayı yazıya çevirir | [ggml-org/whisper.cpp](https://github.com/ggml-org/whisper.cpp), model: OpenAI | MIT |
| Piper | Yanıtı seslendirir | [OHF-Voice/piper1-gpl](https://github.com/OHF-Voice/piper1-gpl) | GPL 3.0 |
| ONNX Runtime | Telefonda Türkçe sesi çalıştırır (yalnızca mobil) | [microsoft/onnxruntime](https://github.com/microsoft/onnxruntime) | MIT |
| dfki (tr_TR) sesi | Türkçe ses | [rhasspy/piper-voices](https://huggingface.co/rhasspy/piper-voices), veri: [dfki-ot-data](https://github.com/marytts/dfki-ot-data) | CC BY-NC-SA 4.0: **ticari olmayan kullanım** |

Model, sürümde iki parça hâlinde durur; birleştirilince Qwen'in yayınladığı dosyanın aynısıdır. Masaüstünde Piper ve Türkçe ses kurulum sırasında kendi yayıncılarından iner. Mobil uygulamada Türkçe ses APK'nin içindedir; Piper kullanılmaz, okunuş kurallarını TALA-OS yazdı.
TALA-OS; Qwen, Alibaba Cloud, OpenAI ya da Open Home Foundation ile bağlantılı değildir.
