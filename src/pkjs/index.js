// PebbleKit JS backend configuration for Pebblescope watchface.
// Provides toggles for 12h/24h, corner complications, BT disconnect alert,
// and wrist-flick date window peek (battery / steps).

var STORAGE_KEY = 'pebblescope_settings_v2';

var DEFAULTS = {
  hourFormat24h: false,
  showDay: true,
  showBattery: true,
  showAmpm: false,
  showBtAlert: true,
  flickMode: 3 // 0=Off, 1=Battery, 2=Steps, 3=Battery+Steps
};

function mergeSettings(overrides) {
  var result = {};
  var k;
  for (k in DEFAULTS) {
    if (Object.prototype.hasOwnProperty.call(DEFAULTS, k)) {
      result[k] = DEFAULTS[k];
    }
  }
  if (overrides && typeof overrides === 'object') {
    for (k in overrides) {
      if (Object.prototype.hasOwnProperty.call(overrides, k) &&
          Object.prototype.hasOwnProperty.call(DEFAULTS, k) &&
          overrides[k] !== undefined) {
        result[k] = overrides[k];
      }
    }
  }
  return result;
}

function loadSettings() {
  try {
    var raw = localStorage.getItem(STORAGE_KEY);
    if (!raw) return mergeSettings(null);
    return mergeSettings(JSON.parse(raw));
  } catch (e) {
    return mergeSettings(null);
  }
}

function sendSettings(s) {
  Pebble.sendAppMessage({
    HOUR_FORMAT_24H: s.hourFormat24h ? 1 : 0,
    SHOW_DAY: s.showDay ? 1 : 0,
    SHOW_BATTERY: s.showBattery ? 1 : 0,
    SHOW_AMPM: s.showAmpm ? 1 : 0,
    SHOW_BT_ALERT: s.showBtAlert ? 1 : 0,
    FLICK_MODE: Number(s.flickMode) || 0
  });
}

function buildConfigHtml(s) {
  function chk(v) { return v ? 'checked' : ''; }
  function sel(v) { return Number(s.flickMode) === v ? 'selected' : ''; }

  return '<!DOCTYPE html><html><head><meta charset="utf-8">' +
    '<meta name="viewport" content="width=device-width,initial-scale=1">' +
    '<title>Pebblescope Settings</title>' +
    '<style>' +
    'body{font-family:-apple-system,sans-serif;background:#e6f7ea;color:#0b3d1e;margin:0;padding:20px;}' +
    '.card{background:#fff;border:2px solid #0b3d1e;border-radius:16px;padding:20px;max-width:420px;margin:0 auto;}' +
    'h1{margin:0 0 4px;font-size:20px;}' +
    'h2{margin:18px 0 8px;font-size:13px;text-transform:uppercase;letter-spacing:.05em;color:#356245;}' +
    'label.row{display:flex;align-items:center;justify-content:space-between;padding:10px 12px;border:1px solid #c6e6ce;border-radius:10px;margin-bottom:8px;cursor:pointer;font-size:14px;}' +
    'select{width:100%;padding:10px;border:1px solid #0b3d1e;border-radius:10px;font-size:14px;background:#f7fcf8;color:#0b3d1e;}' +
    'button{width:100%;padding:12px;border:none;border-radius:10px;background:#ff5500;color:#fff;font-size:16px;font-weight:700;margin-top:16px;cursor:pointer;}' +
    '</style></head><body><div class="card">' +
    '<h1>Pebblescope</h1>' +
    '<h2>Time Format</h2>' +
    '<label class="row"><span>24-Hour Porthole (0–23)</span><input type="checkbox" id="h24" ' + chk(s.hourFormat24h) + '></label>' +
    '<h2>Complications</h2>' +
    '<label class="row"><span>Day of Week (Bottom-Left)</span><input type="checkbox" id="day" ' + chk(s.showDay) + '></label>' +
    '<label class="row"><span>Battery Gauge (Bottom-Right)</span><input type="checkbox" id="bat" ' + chk(s.showBattery) + '></label>' +
    '<label class="row"><span>AM/PM Pill (Top-Left, 12h only)</span><input type="checkbox" id="ampm" ' + chk(s.showAmpm) + '></label>' +
    '<label class="row"><span>BT Disconnect Dot (Top-Right)</span><input type="checkbox" id="bt" ' + chk(s.showBtAlert) + '></label>' +
    '<h2>Wrist-Flick Date Window</h2>' +
    '<select id="flick">' +
    '<option value="3" ' + sel(3) + '>Battery &amp; Steps (cycle on flick)</option>' +
    '<option value="1" ' + sel(1) + '>Battery Only</option>' +
    '<option value="2" ' + sel(2) + '>Steps Only</option>' +
    '<option value="0" ' + sel(0) + '>Off (Always Date)</option>' +
    '</select>' +
    '<button id="save">Save Settings</button>' +
    '</div><script>' +
    'document.getElementById("save").onclick=function(){' +
    'var cfg={' +
    'hourFormat24h:document.getElementById("h24").checked,' +
    'showDay:document.getElementById("day").checked,' +
    'showBattery:document.getElementById("bat").checked,' +
    'showAmpm:document.getElementById("ampm").checked,' +
    'showBtAlert:document.getElementById("bt").checked,' +
    'flickMode:parseInt(document.getElementById("flick").value,10)' +
    '};' +
    'var params=new URLSearchParams(window.location.search);' +
    'var ret=params.get("return_to")||"pebblejs://close#";' +
    'document.location=ret+encodeURIComponent(JSON.stringify(cfg));' +
    '};</script></body></html>';
}

Pebble.addEventListener('ready', function() {
  // Watch persists settings locally in flash; avoid waking Bluetooth on launch.
});

Pebble.addEventListener('showConfiguration', function() {
  var html = buildConfigHtml(loadSettings());
  Pebble.openURL('data:text/html;charset=utf-8,' + encodeURIComponent(html));
});

Pebble.addEventListener('webviewclosed', function(e) {
  if (!e || !e.response) return;
  try {
    var cfg = mergeSettings(JSON.parse(decodeURIComponent(e.response)));
    localStorage.setItem(STORAGE_KEY, JSON.stringify(cfg));
    sendSettings(cfg);
  } catch (err) {
    console.log('Pebblescope config parse error: ' + err);
  }
});
