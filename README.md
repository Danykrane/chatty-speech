# Chatty Speech

Слух и речь для робота: слышит человека поверх собственного голоса робота, отвечает голосом. Русский и английский,
полностью офлайн, C++23 и Qt 6.

![Окно программы](docs/window.jpg)

## Как устроено

![Архитектура](docs/architecture.svg)

| Слой | Что внутри |
|---|---|
| `application/libs/solver` | Вся логика: подавление эха, луч, детектор человека, границы реплик. Без Qt и нейросетевых библиотек |
| `application/libs/models` | Модели через sherpa-onnx: распознавание, синтез, голос диктора; чтение и запись звука |
| `application/libs/handlers` | Записи и расшифровки в SQLite |
| `application/libs/views` | Окно и рабочий поток |
| `application/cli` | `chatty_cli`: калибровка, прогоны и замеры |
| `gui` | Приложение и тема |
| `training` | Обучение детектора человека |

## Сборка

Нужны CMake 3.24+, Ninja, Qt 6.5+, libsndfile и GoogleTest.

```bash
sh scripts/fetch_models.sh
```
```bash
cmake -B build/release -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=<путь к Qt>
```
```bash
cmake --build build/release
```
```bash
ctest --test-dir build/release
```

## Попробовать

Записи в `samples/` полностью синтетические: голоса Supertonic 3 в смоделированной комнате, людей никто не записывал.
Это 6 каналов, 16 кГц: 0 - выход платы, 1-4 - микрофоны, 5 - что играет робот.

| Запись | Что происходит |
|---|---|
| `question.wav` | Вопрос в тишине |
| `interruption_ru.wav` | Робот рассказывает историю, человек перебивает: «Стоп, хватит!», затем «Давай лучше поиграем в города.» |
| `interruption_en.wav` | Робот ведет урок, человек перебивает: "Stop, please. What is the deepest place?" |

Распознать запись из командной строки:

```bash
build/release/application/cli/chatty_cli transcribe models samples/robot.calibration samples/interruption_ru.wav out.csv
```

Открыть окно (macOS):

```bash
build/release/gui/application/chatty_gui.app/Contents/MacOS/chatty_gui samples/question.wav samples/interruption_ru.wav
```

Собрать самплы заново: `samples/make_samples.py`.

Поверх речи робота программа иногда слышит лишние короткие слова («No.», «Стоп.»). На этих записях это тоже видно,
см. «Известные ограничения».

## Голос робота

Все фразы сказаны одним голосом Supertonic 3. Русские и английские озвучила сама программа (`chatty_cli speak`).
Остальные языки сделаны той же моделью напрямую: программа их пока не поддерживает.

**GitHub включает ролики без звука: нажмите play и значок динамика рядом.**

<table>
<tr>
<td width="50%"><b>Русский</b><br>Привет! Я Чатти. Давай поиграем в города, я начну: Архангельск.<video src="https://github.com/user-attachments/assets/63cff5ef-2f6f-4271-8154-e0eb8737ff70"></video></td>
<td width="50%"><b>Русский, числа</b><br>Сегодня 18 декабря, на улице 7 градусов мороза, а урок начнется в 15:30.<video src="https://github.com/user-attachments/assets/91b4ef73-1503-4d01-927a-e4ac4e25df2a"></video></td>
</tr>
<tr>
<td width="50%"><b>Английский</b><br>Hi! I am Chatty. What would you like to talk about today?<video src="https://github.com/user-attachments/assets/a5422e82-b14f-4aff-9b67-3ca368a137d9"></video></td>
<td width="50%"><b>Английский, числа</b><br>The library opens at 9:30, and it is only 5 minutes away.<video src="https://github.com/user-attachments/assets/957289dd-7254-4637-a85b-8b4365975a39"></video></td>
</tr>
<tr>
<td width="50%"><b>Немецкий</b><br>Hallo! Ich bin Chatty. Wollen wir heute zusammen ein Spiel spielen?<video src="https://github.com/user-attachments/assets/c5733e7c-f8cb-4a21-b8d8-36948cf9b6c9"></video></td>
<td width="50%"><b>Французский</b><br>Bonjour ! Je suis Chatty. Veux-tu écouter une histoire avant de dormir ?<video src="https://github.com/user-attachments/assets/a7f397af-d0bb-4aba-92ae-6bd48c980374"></video></td>
</tr>
<tr>
<td width="50%"><b>Испанский</b><br>¡Hola! Soy Chatty. Hoy vamos a aprender cinco palabras nuevas.<video src="https://github.com/user-attachments/assets/e5e1d5f9-a74d-4b16-ac71-f8ef799bb81e"></video></td>
<td width="50%"><b>Итальянский</b><br>Ciao! Sono Chatty. Vuoi ascoltare una storia sulle stelle?<video src="https://github.com/user-attachments/assets/67c45899-9923-4569-95de-cb3501cc3ec1"></video></td>
</tr>
<tr>
<td width="50%"><b>Португальский</b><br>Olá! Eu sou o Chatty. Vamos aprender uma música nova hoje?<video src="https://github.com/user-attachments/assets/97c16200-eb16-4794-9a44-5d371c03aaaa"></video></td>
<td width="50%"><b>Японский</b><br>こんにちは。チャッティです。今日は何をして遊びましょうか。<video src="https://github.com/user-attachments/assets/0597a291-ff6d-42de-8bac-9f5e406eccb5"></video></td>
</tr>
</table>

Исходные wav лежат в `samples/voices`, озвучить заново: `samples/make_voices.py`.

## Метрики

Закрытый набор из 698 записей, обучение и настройка на нем не велись. Apple M1 Pro, распознавание в 2 потока.

| Метрика | Значение | Цель |
|---|---|---|
| WER, русский | 18,4 % | 10 % |
| WER, русский, подростки | **12,9 %** | 15 % |
| WER, английский с акцентом | 37,2 % | 25 % |
| WER, английский, дети | 40,6 % | 20 % |
| WER при эхе 80 %: канал платы → наш тракт | **85,2 % → 29,9 %** | в 0,7 раза |
| «Мне / не мне», F1 | **0,954** | 0,9 |
| «Стоп» поверх робота (80 %), полнота | 73 % | 90 % |
| Ложные «стоп» на 100 записей | 2,9 | 1 |
| Конец речи → текст, p90 | 0,44 с | 0,4 с |
| Задержка обработки звука | **32 мс** | 50 мс |
| Синтез: RTF | **0,17** | 0,5 |
| Синтез: первый звук, p90 | 0,6 с | 0,3 с |
| Память при распознавании | **0,8 ГБ** (до 1,6 ГБ на записи в полчаса) | 2 ГБ |

Жирным отмечено то, что достигло цели.

На живых разговорах с роботом (52 минуты) «стоп» найден 6 раз из 6, у штатной системы робота 4 из 6. Но WER людей
пока хуже: 153 % против 83 % у робота. Причина в лишних коротких словах, см. ниже.

## Известные ограничения

- В живом разговоре остаток голоса робота иногда принимается за короткие слова человека.
- Первый звук синтеза ждет всю фразу: Supertonic 3 не отдает ее по частям.
- Ударением в омографах («замок», «мука») управлять нельзя.
- Дети и сильный акцент распознаются заметно хуже взрослых.
- Калибровка своя у каждого робота: `chatty_cli calibrate`.

## Модели и лицензии

| Модель | Зачем | Лицензия |
|---|---|---|
| GigaAM v4 ru-en | распознавание | MIT |
| Supertonic 3 | синтез | OpenRAIL-M, есть ограничения на использование |
| CAM++ zh-en | сравнение голосов | Apache-2.0 |
| sherpa-onnx | запуск моделей | Apache-2.0 |

Шрифт Noto Sans - SIL OFL 1.1, Qt 6 - LGPL-3.0.

`person_detector.bin` - своя сеть на 17 тыс. весов, обучена на отдельной части закрытого набора, не на той, где
считались метрики. Самих записей она не содержит.
Обучить на своих данных: `training/train_person_detector.py`.
