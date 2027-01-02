TALA-OS'un Türkçe sesli asistanı. Konuşarak soru sorun, uygulama açın; telefonda sayaç, alarm, not ve anımsatıcı da kurdurun. Her şey kendi cihazınızda çalışır: sesiniz ve sorularınız internete gönderilmez.

**Bu dosyaları elle indirmeniz gerekmez.** TALA-OS ve TALA-OS Mobil, asistanı ilk açışınızda modeli buradan indirir.

| Dosya | Ne için |
|---|---|
| `Qwen3-4B-Q4_K_M.gguf.parca1`, `.parca2` | Yapay zekâ modeli. GitHub'da bir dosya en çok 2 GB olabildiği için iki parçadır |
| `SHA256SUMS-model.txt` | Dosyaların özetleri |
| `LICENSE-Qwen3.txt` | Modelin lisansı (Apache 2.0) |

**Modeli TALA-OS eğitmedi.** Asistan, Qwen ekibinin (Alibaba Cloud) açık kaynaklı [Qwen3-4B](https://huggingface.co/Qwen/Qwen3-4B-GGUF) modelini değiştirmeden kullanır. Konuşma tanıma için Whisper, Türkçe ses için Piper'ın tr_TR-dfki sesi kullanılır. Bütün lisanslar: [asistan/LISANSLAR.md](https://github.com/teoman2121/TALA-OS/blob/main/asistan/LISANSLAR.md)

**Bilmeniz gerekenler**

- Yanıtlar yanlış olabilir; önemli bilgileri doğrulayın. Küçük bir model olduğundan genel bilgi sorularında yanılabilir.
- Yapay zekâ için en az 6 GB bellek gerekir. İndirme boyutu yaklaşık 2,8 GB'dır.
- Türkçe ses yalnızca ticari olmayan kullanım içindir (CC BY-NC-SA 4.0).

TALA-OS bağımsız bir projedir; Qwen, Alibaba Cloud ya da OpenAI ile bağlantılı değildir.
