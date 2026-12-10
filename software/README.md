# Программная часть

| Папка | Что внутри |
|---|---|
| `server/` | Node.js-мост: HTTP-статика, WebSocket, COM-порт, REST (`/api/position`, `/api/goto`, `/api/stop`, `/api/ports`) |
| `web/` | страницы: `index.html` (веб-интерфейс с картами и спутниками), `rotator_ws.html` (пульт по WebSocket, вшивается в ESP32), `rotator_map_control.html` (пульт по Web Serial, без сервера), `New/index.html` (мобильная версия) |

## Сервер

```bash
cd server
npm install
node server.js COM3 9600 3000     # COM-порт, скорость, HTTP-порт
npm run list-ports                # список доступных портов
```

Протокол WebSocket совпадает с прошивкой ESP32: `{type:"goto"|"stop"|"rotate"|"query"|"raw"}`,
ответы `{type:"position"|"serial"|"raw"|"error"}`. Одна и та же страница работает и с Node-сервером,
и с ESP32.

## Ограничения

- авторизации нет: сервер слушает все интерфейсы, WebSocket без проверки Origin. Для локальной
  сети это удобно, для публикации в интернет — не годится;
- страницы тянут Leaflet и satellite.js с CDN: без интернета карта и спутники не загрузятся
  (управление при этом работает);
- `New/index.html` сервер не раздаёт — это экспериментальная мобильная вёрстка.
