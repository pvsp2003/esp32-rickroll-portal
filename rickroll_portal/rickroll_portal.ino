// =========================================================================
// ESP32 Captive-Portal Rickroll  --  OFFLINE VIDEO edition (harmless prank)
// Open WiFi AP. When a phone connects, its captive-portal check auto-opens a
// page served by the ESP32 that plays a short rickroll video stored ON THE
// BOARD (LittleFS) -- no internet needed. No data is collected or stored.
//
// Keep it friendly: don't name the SSID after a real network/brand, and
// don't run it where a fake "sign-in" page could cause real confusion.
// =========================================================================
#include <WiFi.h>
#include <DNSServer.h>
#include <WebServer.h>
#include <LittleFS.h>

// ASCII, <= 32 chars. Keep it generic, not a real nearby network or brand.
static const char *AP_SSID = "Free 5G WiFi";

static const byte  DNS_PORT = 53;
static IPAddress   apIP(192, 168, 4, 1);
static DNSServer   dnsServer;
static WebServer   server(80);
static bool        fsReady = false;

// Captive page. The <video> plays the on-board file /rr.mp4. Mobile webviews
// block autoplay WITH sound, so a big TAP overlay starts it (that user tap
// unlocks audio). A CSS fallback shows if video can't play.
static const char PAGE[] PROGMEM = R"HTML(
<!DOCTYPE html><html><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Connecting...</title>
<style>
  html,body{margin:0;height:100%;background:#000;color:#fff;overflow:hidden;
    font-family:system-ui,Arial,sans-serif;text-align:center}
  .wrap{height:100%;display:flex;flex-direction:column;align-items:center;
    justify-content:center;gap:14px;padding:16px;box-sizing:border-box}
  video{max-width:100%;max-height:70vh;border-radius:14px;background:#111}
  h1{font-size:clamp(22px,7vw,44px);margin:0;
    background:linear-gradient(90deg,#ff004c,#ffb400,#00e5ff,#b400ff,#ff004c);
    background-size:300% 100%;-webkit-background-clip:text;background-clip:text;
    color:transparent;animation:flow 4s linear infinite}
  @keyframes flow{to{background-position:300% 0}}
  small{opacity:.6}
</style></head><body>
<div class="wrap">
  <h1>YOU'VE BEEN RICKROLLED</h1>
  <video id="v" src="/rr.mp4" playsinline loop autoplay controls>
    🕺 Never gonna give you up...
  </video>
  <p><small>(No internet here. You just got got. 😄)</small></p>
</div>
<script>
  var v=document.getElementById('v');
  // Try to play WITH sound right away.
  v.muted=false;
  v.play().catch(function(){
    // Browser blocked unmuted autoplay -> play muted now, unmute on first touch.
    v.muted=true; v.play().catch(function(){});
    function go(){ v.muted=false; v.play().catch(function(){}); }
    document.addEventListener('touchstart',go,{once:true});
    document.addEventListener('click',go,{once:true});
  });
</script>
</body></html>
)HTML";

// Page served inside the iOS Captive Network Assistant (the popup). The CNA
// blocks autoplay, so it needs one explicit tap to play the video with sound.
static const char PAGE_CNA[] PROGMEM = R"HTML(
<!DOCTYPE html><html><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Connecting...</title>
<style>
  html,body{margin:0;height:100%;background:#000;color:#fff;overflow:hidden;
    font-family:system-ui,Arial,sans-serif;text-align:center}
  .wrap{height:100%;display:flex;flex-direction:column;align-items:center;
    justify-content:center;gap:14px;padding:16px;box-sizing:border-box}
  video{max-width:100%;max-height:60vh;border-radius:14px;background:#111}
  h1{font-size:clamp(22px,7vw,40px);margin:0;
    background:linear-gradient(90deg,#ff004c,#ffb400,#00e5ff,#b400ff,#ff004c);
    background-size:300% 100%;-webkit-background-clip:text;background-clip:text;
    color:transparent;animation:flow 4s linear infinite}
  @keyframes flow{to{background-position:300% 0}}
  button{padding:16px 30px;border:0;border-radius:40px;background:#ff004c;color:#fff;
    font-weight:800;font-size:20px;box-shadow:0 6px 24px rgba(255,0,76,.5)}
  small{opacity:.6}
</style></head><body>
<div class="wrap">
  <h1>YOU'VE BEEN RICKROLLED</h1>
  <video id="v" src="/rr.mp4" playsinline loop controls>🕺</video>
  <button id="b">&#9654; TAP TO PLAY &#128266;</button>
  <p><small>No sound/video? Tap Cancel &rarr; Use Without Internet &rarr; open Safari.</small></p>
</div>
<script>
  var v=document.getElementById('v'), b=document.getElementById('b');
  b.onclick=function(){ v.muted=false; v.play().catch(function(){}); b.style.display='none'; };
</script>
</body></html>
)HTML";

static void sendPage() {
  // iOS captive popup identifies itself as "CaptiveNetworkSupport".
  if (server.header("User-Agent").indexOf("CaptiveNetworkSupport") >= 0)
    server.send_P(200, "text/html", PAGE_CNA);
  else
    server.send_P(200, "text/html", PAGE);
}

// Captive-portal detectors trust a 302 redirect far more than a 200 page:
// bounce every probe to our root, which serves the rickroll.
static void sendRedirect() {
  server.sendHeader("Location", "http://192.168.4.1/", true);
  server.send(302, "text/plain", "");
}

static void sendVideo() {
  if (!fsReady) { server.send(404, "text/plain", "no fs"); return; }
  File f = LittleFS.open("/rr.mp4", "r");
  if (!f) { server.send(404, "text/plain", "no file"); return; }
  server.streamFile(f, "video/mp4");
  f.close();
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\n--- ESP32 Captive-Portal Rickroll (offline video) ---");

  // LittleFS lives in the 'spiffs' partition; do NOT auto-format (that would
  // wipe the video we flashed separately).
  fsReady = LittleFS.begin(false);
  if (fsReady) {
    File f = LittleFS.open("/rr.mp4", "r");
    Serial.printf("[FS] mounted. /rr.mp4 %s", f ? "found, " : "MISSING\n");
    if (f) { Serial.printf("%u bytes\n", (unsigned)f.size()); f.close(); }
  } else {
    Serial.println("[FS] mount FAILED (did the LittleFS image get flashed?)");
  }

  WiFi.mode(WIFI_AP);
  WiFi.softAPConfig(apIP, apIP, IPAddress(255, 255, 255, 0));
  bool ok = WiFi.softAP(AP_SSID);
  Serial.printf("[AP] SSID \"%s\" %s\n", AP_SSID, ok ? "up" : "FAILED");
  Serial.print("[AP] IP: "); Serial.println(WiFi.softAPIP());

  dnsServer.start(DNS_PORT, "*", apIP);

  server.on("/", sendPage);                       // the actual rickroll page
  server.on("/rr.mp4", sendVideo);                // the on-board video
  // Every OS connectivity-probe -> 302 redirect to "/", which triggers the
  // "sign in to network" portal flow.
  server.on("/generate_204", sendRedirect);       // Android
  server.on("/gen_204", sendRedirect);
  server.on("/hotspot-detect.html", sendRedirect);// iOS / macOS
  server.on("/library/test/success.html", sendRedirect);
  server.on("/connecttest.txt", sendRedirect);    // Windows
  server.on("/ncsi.txt", sendRedirect);
  server.on("/fwlink", sendRedirect);
  server.on("/canonical.html", sendRedirect);     // Firefox
  server.on("/redirect", sendRedirect);
  server.onNotFound(sendRedirect);                // catch-all -> redirect to portal

  // Capture User-Agent so sendPage() can tell the iOS captive popup apart.
  const char *hdrs[] = {"User-Agent"};
  server.collectHeaders(hdrs, 1);
  server.begin();

  Serial.println("[WEB] Running. Connect a phone to the AP to get rolled.");
}

void loop() {
  dnsServer.processNextRequest();
  server.handleClient();
}
