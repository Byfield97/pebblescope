// PebbleKit JS backend configuration & Pebble Weather Plugin bridge for Pebblescope.
// Provides toggles for 12h/24h, corner complications, BT disconnect alert,
// top-right weather pill, temperature unit, and wrist-flick date window peek.

var STORAGE_KEY = 'pebblescope_settings_v4';

var DEFAULTS = {
  themeId: 0,         // 0=Vintage Mint, 1=Classic Panda, 2=Stealth Night, 3=Navy Cockpit, 4=Caution Yellow
  hourFormat24h: false,
  showDay: true,
  showBattery: true,
  showAmpm: false,
  showBtAlert: true,
  weatherPillMode: 2, // 0=Off, 1=Temp Only, 2=Icon + Temp
  tempUnit: 0,        // 0=Auto (Plugin), 1=F, 2=C
  flickMode: 4        // 0=Off, 1=Battery, 2=Steps, 3=Battery+Steps, 4=Weather+Battery+Steps, 5=Weather Only
};

var lastRawWeather = null; // { value: number, unit: string, cond: number }
var lastSentWeather = null; // { temp: number, cond: number }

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
    THEME_ID: Number(s.themeId) || 0,
    HOUR_FORMAT_24H: s.hourFormat24h ? 1 : 0,
    SHOW_DAY: s.showDay ? 1 : 0,
    SHOW_BATTERY: s.showBattery ? 1 : 0,
    SHOW_AMPM: s.showAmpm ? 1 : 0,
    SHOW_BT_ALERT: s.showBtAlert ? 1 : 0,
    WEATHER_PILL_MODE: Number(s.weatherPillMode) || 0,
    TEMP_UNIT: Number(s.tempUnit) || 0,
    FLICK_MODE: Number(s.flickMode) || 0
  });
}

function convertTemp(value, unitStr, pref) {
  var v = Number(value);
  if (isNaN(v)) return null;
  var u = String(unitStr || '').toUpperCase();
  var isK = u.indexOf('K') !== -1;
  var isF = u.indexOf('F') !== -1;
  if (isK) {
    v = v - 273.15;
    isF = false;
  }
  if (pref === 1) { // Force F
    return Math.round(isF ? v : (v * 9 / 5 + 32));
  }
  if (pref === 2) { // Force C
    return Math.round(isF ? ((v - 32) * 5 / 9) : v);
  }
  return Math.round(v); // Auto (plugin unit; Kelvin already normalized to C)
}

function mapCondition(condProp) {
  if (!condProp) return 0;
  var raw = '';
  if (typeof condProp === 'string') {
    raw = condProp;
  } else if (condProp.condition_code) {
    raw = String(condProp.condition_code);
  } else if (condProp.shortText && condProp.shortText.text) {
    raw = String(condProp.shortText.text);
  } else if (condProp.text) {
    raw = String(condProp.text);
  }
  var c = raw.toLowerCase();
  if (!c) return 0;
  if (c.indexOf('storm') !== -1 || c.indexOf('thunder') !== -1 || c.indexOf('lightning') !== -1) return 6;
  if (c.indexOf('snow') !== -1 || c.indexOf('sleet') !== -1 || c.indexOf('ice') !== -1 ||
      c.indexOf('blizzard') !== -1 || c.indexOf('flurr') !== -1) return 5;
  if (c.indexOf('rain') !== -1 || c.indexOf('shower') !== -1 || c.indexOf('drizzle') !== -1) return 4;
  if (c.indexOf('partly') !== -1 || c.indexOf('few') !== -1 || c.indexOf('scattered') !== -1) return 2;
  if (c.indexOf('cloud') !== -1 || c.indexOf('overcast') !== -1 || c.indexOf('fog') !== -1 ||
      c.indexOf('mist') !== -1 || c.indexOf('haze') !== -1 || c.indexOf('wind') !== -1) return 3;
  if (c.indexOf('sun') !== -1 || c.indexOf('clear') !== -1 || c.indexOf('fair') !== -1) return 1;
  return 0;
}

function sendWeatherIfChanged(force) {
  if (!lastRawWeather) return;
  var s = loadSettings();
  var temp = convertTemp(lastRawWeather.value, lastRawWeather.unit, Number(s.tempUnit) || 0);
  if (temp === null) return;
  var cond = lastRawWeather.cond || 0;
  if (!force && lastSentWeather &&
      lastSentWeather.temp === temp &&
      lastSentWeather.cond === cond) {
    return;
  }
  lastSentWeather = { temp: temp, cond: cond };
  Pebble.sendAppMessage({
    WEATHER_TEMP: temp,
    WEATHER_COND: cond
  });
}

function handleWeatherUpdate(update) {
  if (!update || !update.instances || !update.instances.length) return;
  var inst = update.instances[0];
  var props = inst && inst.properties;
  if (!props || !props.temperature) return;

  var tProp = props.temperature;
  var rawVal = null;
  var rawUnit = '';
  if (tProp.numericValue && tProp.numericValue.value !== undefined) {
    rawVal = Number(tProp.numericValue.value);
    rawUnit = tProp.numericValue.unit || '';
  } else if (tProp.shortText && tProp.shortText.text) {
    var m = String(tProp.shortText.text).match(/-?\d+(\.\d+)?/);
    if (m) rawVal = parseFloat(m[0]);
    rawUnit = String(tProp.shortText.text);
  }
  if (rawVal === null || isNaN(rawVal)) return;

  lastRawWeather = {
    value: rawVal,
    unit: rawUnit,
    cond: mapCondition(props.condition)
  };
  sendWeatherIfChanged(false);
}

function subscribeToWeather() {
  if (typeof Pebble.subscribeToSource !== 'function') {
    return;
  }
  try {
    Pebble.subscribeToSource({
      category: 'weather',
      item: 'location',
      properties: ['temperature', 'condition'],
      onData: handleWeatherUpdate,
      onError: function(err) {
        console.log('Pebblescope weather plugin error: ' + JSON.stringify(err));
      }
    });
  } catch (e) {
    console.log('Pebblescope subscribeToSource failed: ' + e);
  }
}

function buildConfigHtml(s) {
  function chk(v) { return v ? 'checked' : ''; }
  function sel(field, v) { return Number(field) === v ? 'selected' : ''; }
  function rchk(v) { return Number(s.themeId) === v ? 'checked' : ''; }
  function swatch(dial, pri, hand) {
    return '<span class="sw">' +
      '<i style="background:' + dial + '"></i>' +
      '<i style="background:' + pri + '"></i>' +
      '<i style="background:' + hand + '"></i>' +
      '</span>';
  }

  return '<!DOCTYPE html><html><head><meta charset="utf-8">' +
    '<meta name="viewport" content="width=device-width,initial-scale=1">' +
    '<title>Pebblescope Settings</title>' +
    '<style>' +
    'body{font-family:-apple-system,sans-serif;background:#e6f7ea;color:#0b3d1e;margin:0;padding:20px;}' +
    '.card{background:#fff;border:2px solid #0b3d1e;border-radius:16px;padding:20px;max-width:420px;margin:0 auto;}' +
    'h1{margin:0 0 4px;font-size:20px;}' +
    'h2{margin:18px 0 8px;font-size:13px;text-transform:uppercase;letter-spacing:.05em;color:#356245;}' +
    'label.row{display:flex;align-items:center;justify-content:space-between;padding:10px 12px;border:1px solid #c6e6ce;border-radius:10px;margin-bottom:8px;cursor:pointer;font-size:14px;}' +
    'label.trow{display:flex;align-items:center;justify-content:space-between;padding:9px 12px;border:1px solid #c6e6ce;border-radius:10px;margin-bottom:7px;cursor:pointer;font-size:14px;}' +
    '.tinfo{display:flex;align-items:center;gap:10px;}' +
    '.tname{display:flex;flex-direction:column;}' +
    '.tsub{font-size:11px;color:#4f7a5e;}' +
    '.sw{display:inline-flex;gap:3px;align-items:center;}' +
    '.sw i{display:inline-block;width:13px;height:13px;border-radius:50%;border:1px solid rgba(0,0,0,.25);}' +
    'label.lbl{display:block;font-size:13px;color:#356245;margin:10px 0 4px;}' +
    'select{width:100%;padding:10px;border:1px solid #0b3d1e;border-radius:10px;font-size:14px;background:#f7fcf8;color:#0b3d1e;margin-bottom:6px;}' +
    'p.note{margin:4px 0 0;font-size:12px;color:#4f7a5e;}' +
    'button{width:100%;padding:12px;border:none;border-radius:10px;background:#ff5500;color:#fff;font-size:16px;font-weight:700;margin-top:16px;cursor:pointer;}' +
    '</style></head><body><div class="card">' +
    '<h1>Pebblescope</h1>' +
    '<h2>Color Theme</h2>' +
    '<label class="trow"><span class="tinfo"><input type="radio" name="theme" value="0" ' + rchk(0) + '><span class="tname"><strong>Vintage Mint</strong><span class="tsub">Original retro dial</span></span></span>' + swatch('#aaffaa', '#005500', '#ff5500') + '</label>' +
    '<label class="trow"><span class="tinfo"><input type="radio" name="theme" value="1" ' + rchk(1) + '><span class="tname"><strong>Classic Panda</strong><span class="tsub">High contrast light</span></span></span>' + swatch('#ffffff', '#000000', '#ff0000') + '</label>' +
    '<label class="trow"><span class="tinfo"><input type="radio" name="theme" value="2" ' + rchk(2) + '><span class="tname"><strong>Stealth Night</strong><span class="tsub">High contrast dark</span></span></span>' + swatch('#000000', '#ffffff', '#ff5500') + '</label>' +
    '<label class="trow"><span class="tinfo"><input type="radio" name="theme" value="3" ' + rchk(3) + '><span class="tname"><strong>Navy Cockpit</strong><span class="tsub">Deep blue &amp; white</span></span></span>' + swatch('#000055', '#ffffff', '#ff5500') + '</label>' +
    '<label class="trow"><span class="tinfo"><input type="radio" name="theme" value="4" ' + rchk(4) + '><span class="tname"><strong>Caution Yellow</strong><span class="tsub">High-vis racing</span></span></span>' + swatch('#ffffaa', '#000000', '#ff0000') + '</label>' +
    '<h2>Time Format</h2>' +
    '<label class="row"><span>24-Hour Porthole (0–23)</span><input type="checkbox" id="h24" ' + chk(s.hourFormat24h) + '></label>' +
    '<h2>Complications</h2>' +
    '<label class="row"><span>Day of Week (Bottom-Left)</span><input type="checkbox" id="day" ' + chk(s.showDay) + '></label>' +
    '<label class="row"><span>Battery Gauge (Bottom-Right)</span><input type="checkbox" id="bat" ' + chk(s.showBattery) + '></label>' +
    '<label class="row"><span>AM/PM Pill (Top-Left, 12h only)</span><input type="checkbox" id="ampm" ' + chk(s.showAmpm) + '></label>' +
    '<label class="row"><span>BT Disconnect Dot (Top-Right)</span><input type="checkbox" id="bt" ' + chk(s.showBtAlert) + '></label>' +
    '<h2>Weather (Pebble Weather Plugin)</h2>' +
    '<label class="lbl" for="wpill">Top-Right Weather Pill</label>' +
    '<select id="wpill">' +
    '<option value="2" ' + sel(s.weatherPillMode, 2) + '>Icon &amp; Temp</option>' +
    '<option value="1" ' + sel(s.weatherPillMode, 1) + '>Temp Only</option>' +
    '<option value="0" ' + sel(s.weatherPillMode, 0) + '>Off</option>' +
    '</select>' +
    '<label class="lbl" for="tunit">Temperature Unit</label>' +
    '<select id="tunit">' +
    '<option value="0" ' + sel(s.tempUnit, 0) + '>Auto (Plugin Default)</option>' +
    '<option value="1" ' + sel(s.tempUnit, 1) + '>Fahrenheit (&deg;F)</option>' +
    '<option value="2" ' + sel(s.tempUnit, 2) + '>Celsius (&deg;C)</option>' +
    '</select>' +
    '<p class="note">BT disconnect alert automatically hides the weather pill when offline.</p>' +
    '<h2>Wrist-Flick Date Window</h2>' +
    '<select id="flick">' +
    '<option value="4" ' + sel(s.flickMode, 4) + '>Weather, Battery &amp; Steps</option>' +
    '<option value="5" ' + sel(s.flickMode, 5) + '>Weather Only</option>' +
    '<option value="3" ' + sel(s.flickMode, 3) + '>Battery &amp; Steps</option>' +
    '<option value="1" ' + sel(s.flickMode, 1) + '>Battery Only</option>' +
    '<option value="2" ' + sel(s.flickMode, 2) + '>Steps Only</option>' +
    '<option value="0" ' + sel(s.flickMode, 0) + '>Off (Always Date)</option>' +
    '</select>' +
    '<button id="save">Save Settings</button>' +
    '</div><script>' +
    'document.getElementById("save").onclick=function(){' +
    'var te=document.querySelector("input[name=theme]:checked");' +
    'var cfg={' +
    'themeId:te?parseInt(te.value,10):0,' +
    'hourFormat24h:document.getElementById("h24").checked,' +
    'showDay:document.getElementById("day").checked,' +
    'showBattery:document.getElementById("bat").checked,' +
    'showAmpm:document.getElementById("ampm").checked,' +
    'showBtAlert:document.getElementById("bt").checked,' +
    'weatherPillMode:parseInt(document.getElementById("wpill").value,10),' +
    'tempUnit:parseInt(document.getElementById("tunit").value,10),' +
    'flickMode:parseInt(document.getElementById("flick").value,10)' +
    '};' +
    'var params=new URLSearchParams(window.location.search);' +
    'var ret=params.get("return_to")||"pebblejs://close#";' +
    'document.location=ret+encodeURIComponent(JSON.stringify(cfg));' +
    '};</script></body></html>';
}

Pebble.addEventListener('ready', function() {
  // Watch persists settings locally in flash; subscribe only to weather plugin pushes.
  subscribeToWeather();
});

Pebble.addEventListener('showConfiguration', function() {
  var html = buildConfigHtml(loadSettings());
  Pebble.openURL('data:text/html;charset=utf-8,' + encodeURIComponent(html));
});

Pebble.addEventListener('webviewclosed', function(e) {
  if (!e || !e.response) return;
  try {
    var prevUnit = Number(loadSettings().tempUnit) || 0;
    var cfg = mergeSettings(JSON.parse(decodeURIComponent(e.response)));
    localStorage.setItem(STORAGE_KEY, JSON.stringify(cfg));
    sendSettings(cfg);
    if (lastRawWeather && prevUnit !== (Number(cfg.tempUnit) || 0)) {
      sendWeatherIfChanged(true);
    }
  } catch (err) {
    console.log('Pebblescope config parse error: ' + err);
  }
});
