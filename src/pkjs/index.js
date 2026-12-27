// PebbleKit JS backend configuration & Pebble Weather Plugin bridge for Pebblescope.
// Provides toggles for 12h/24h, color themes, Auto Day/Night sunrise/sunset switching,
// corner complications, BT disconnect alert, top-right weather pill, temp unit, and flick peek.

var STORAGE_KEY = 'pebblescope_settings_v5';
var SUN_CACHE_KEY = 'pebblescope_sun_cache';

var DEFAULTS = {
  themeId: 0,         // 0=Vintage Mint, 1=Classic Panda, 2=Stealth Night, 3=Navy Cockpit, 4=Caution Yellow
  autoDayNight: false,
  nightThemeId: 2,    // Default night theme: Stealth Night
  hourFormat24h: false,
  showDay: true,
  showBattery: true,
  showAmpm: false,
  showBtAlert: true,
  weatherPillMode: 2, // 0=Off, 1=Temp Only, 2=Icon + Temp
  tempUnit: 0,        // 0=Auto (Plugin), 1=F, 2=C
  flickMode: 4        // 0=Off, 1=Battery, 2=Steps, 3=Battery+Steps, 4=Weather+Battery+Steps, 5=Weather Only
};

var lastRawWeather = null;   // { value: number, unit: string, cond: number }
var lastSentWeather = null;  // { temp: number, cond: number }
var lastSentSun = null;      // { sunriseMin: number, sunsetMin: number }
var hasPluginSun = false;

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
    AUTO_DAY_NIGHT: s.autoDayNight ? 1 : 0,
    NIGHT_THEME_ID: (s.nightThemeId !== undefined) ? (Number(s.nightThemeId) || 0) : 2,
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

function parseSunMinutes(prop) {
  if (prop === null || prop === undefined) return null;
  var num = null;
  var str = null;

  if (typeof prop === 'number') {
    num = prop;
  } else if (typeof prop === 'string') {
    str = prop;
  } else if (typeof prop === 'object') {
    if (prop.timestamp !== undefined) {
      num = Number(prop.timestamp);
    } else if (prop.numericValue && prop.numericValue.value !== undefined) {
      num = Number(prop.numericValue.value);
    } else if (prop.shortText && prop.shortText.text) {
      str = String(prop.shortText.text);
    } else if (prop.text) {
      str = String(prop.text);
    } else if (prop.value !== undefined) {
      if (typeof prop.value === 'number') num = prop.value;
      else str = String(prop.value);
    }
  }

  if (num !== null && !isNaN(num) && num > 0) {
    var ms = (num < 1e11) ? (num * 1000) : num;
    var dt = new Date(ms);
    if (!isNaN(dt.getTime())) {
      return dt.getHours() * 60 + dt.getMinutes();
    }
  }

  if (str) {
    var parsed = Date.parse(str);
    if (!isNaN(parsed)) {
      var d2 = new Date(parsed);
      return d2.getHours() * 60 + d2.getMinutes();
    }
    var m = str.match(/(\d{1,2}):(\d{2})\s*(am|pm)?/i);
    if (m) {
      var hh = parseInt(m[1], 10);
      var mm = parseInt(m[2], 10);
      var ap = m[3] ? m[3].toLowerCase() : '';
      if (ap === 'pm' && hh < 12) hh += 12;
      if (ap === 'am' && hh === 12) hh = 0;
      if (hh >= 0 && hh < 24 && mm >= 0 && mm < 60) {
        return hh * 60 + mm;
      }
    }
  }
  return null;
}

function sendSunIfChanged(sunriseMin, sunsetMin, force) {
  if (sunriseMin === null || sunsetMin === null) return;
  if (sunriseMin < 0 || sunriseMin > 1439 || sunsetMin < 0 || sunsetMin > 1439) return;
  if (!force && lastSentSun &&
      lastSentSun.sunriseMin === sunriseMin &&
      lastSentSun.sunsetMin === sunsetMin) {
    return;
  }
  lastSentSun = { sunriseMin: sunriseMin, sunsetMin: sunsetMin };
  Pebble.sendAppMessage({
    SUNRISE_MIN: sunriseMin,
    SUNSET_MIN: sunsetMin
  });
}

// Offline NOAA-style solar calculation (pure ES5, zenith 90.833 deg)
function computeSunTimes(lat, lon, date) {
  var rad = Math.PI / 180;
  var deg = 180 / Math.PI;
  var start = new Date(date.getFullYear(), 0, 0);
  var dayOfYear = Math.floor((date - start) / 86400000);
  var gamma = (2 * Math.PI / 365) * (dayOfYear - 1);

  var eqtime = 229.18 * (
    0.000075 +
    0.001868 * Math.cos(gamma) -
    0.032077 * Math.sin(gamma) -
    0.014615 * Math.cos(2 * gamma) -
    0.040849 * Math.sin(2 * gamma)
  );
  var decl = 0.006918 -
    0.399912 * Math.cos(gamma) +
    0.070257 * Math.sin(gamma) -
    0.006758 * Math.cos(2 * gamma) +
    0.000907 * Math.sin(2 * gamma) -
    0.002697 * Math.cos(3 * gamma) +
    0.00148 * Math.sin(3 * gamma);

  var latRad = lat * rad;
  var cosH = (Math.cos(90.833 * rad) / (Math.cos(latRad) * Math.cos(decl))) -
             (Math.tan(latRad) * Math.tan(decl));
  if (cosH > 1 || cosH < -1) {
    return null; // Polar day or night
  }
  var ha = Math.acos(cosH) * deg;
  var tzOffsetMin = -date.getTimezoneOffset(); // East positive
  var sunriseUtc = 720 - 4 * (lon + ha) - eqtime;
  var sunsetUtc = 720 - 4 * (lon - ha) - eqtime;

  var sr = Math.round(sunriseUtc + tzOffsetMin);
  var ss = Math.round(sunsetUtc + tzOffsetMin);
  sr = ((sr % 1440) + 1440) % 1440;
  ss = ((ss % 1440) + 1440) % 1440;
  return { sunriseMin: sr, sunsetMin: ss };
}

function todayKey() {
  var d = new Date();
  return d.getFullYear() + '-' + (d.getMonth() + 1) + '-' + d.getDate();
}

function refreshFallbackSunTimes() {
  if (hasPluginSun) return;
  var s = loadSettings();
  if (!s.autoDayNight) return;

  var key = todayKey();
  try {
    var cached = JSON.parse(localStorage.getItem(SUN_CACHE_KEY) || 'null');
    if (cached && cached.day === key &&
        typeof cached.sunriseMin === 'number' &&
        typeof cached.sunsetMin === 'number') {
      sendSunIfChanged(cached.sunriseMin, cached.sunsetMin, false);
      return;
    }
  } catch (e) {}

  if (!navigator.geolocation || typeof navigator.geolocation.getCurrentPosition !== 'function') {
    return;
  }
  navigator.geolocation.getCurrentPosition(
    function(pos) {
      if (hasPluginSun) return;
      var times = computeSunTimes(pos.coords.latitude, pos.coords.longitude, new Date());
      if (!times) return;
      try {
        localStorage.setItem(SUN_CACHE_KEY, JSON.stringify({
          day: key,
          sunriseMin: times.sunriseMin,
          sunsetMin: times.sunsetMin
        }));
      } catch (e) {}
      sendSunIfChanged(times.sunriseMin, times.sunsetMin, false);
    },
    function(err) {
      console.log('Pebblescope sun fallback geolocation error: ' + (err && err.message));
    },
    { timeout: 10000, maximumAge: 3600000 }
  );
}

function sendWeatherAndSunIfChanged(forceWeather, sunriseMin, sunsetMin) {
  var payload = {};
  var hasPayload = false;

  if (lastRawWeather) {
    var s = loadSettings();
    var temp = convertTemp(lastRawWeather.value, lastRawWeather.unit, Number(s.tempUnit) || 0);
    if (temp !== null) {
      var cond = lastRawWeather.cond || 0;
      if (forceWeather || !lastSentWeather ||
          lastSentWeather.temp !== temp ||
          lastSentWeather.cond !== cond) {
        lastSentWeather = { temp: temp, cond: cond };
        payload.WEATHER_TEMP = temp;
        payload.WEATHER_COND = cond;
        hasPayload = true;
      }
    }
  }

  if (sunriseMin !== null && sunsetMin !== null &&
      sunriseMin >= 0 && sunriseMin <= 1439 &&
      sunsetMin >= 0 && sunsetMin <= 1439) {
    if (!lastSentSun ||
        lastSentSun.sunriseMin !== sunriseMin ||
        lastSentSun.sunsetMin !== sunsetMin) {
      lastSentSun = { sunriseMin: sunriseMin, sunsetMin: sunsetMin };
      payload.SUNRISE_MIN = sunriseMin;
      payload.SUNSET_MIN = sunsetMin;
      hasPayload = true;
    }
  }

  if (hasPayload) {
    Pebble.sendAppMessage(payload);
  }
}

function handleWeatherUpdate(update) {
  if (!update || !update.instances || !update.instances.length) return;
  var inst = update.instances[0];
  var props = inst && inst.properties;
  if (!props) return;

  if (props.temperature) {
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
    if (rawVal !== null && !isNaN(rawVal)) {
      lastRawWeather = {
        value: rawVal,
        unit: rawUnit,
        cond: mapCondition(props.condition_code || props.condition)
      };
    }
  }

  var sr = parseSunMinutes(props.sunrise);
  var ss = parseSunMinutes(props.sunset);
  if (sr !== null && ss !== null) {
    hasPluginSun = true;
  }

  sendWeatherAndSunIfChanged(false, sr, ss);
}

function subscribeToWeather() {
  if (typeof Pebble.subscribeToSource !== 'function') {
    return;
  }
  try {
    Pebble.subscribeToSource({
      category: 'weather',
      item: 'location',
      properties: ['temperature', 'condition', 'condition_code', 'sunrise', 'sunset'],
      onData: handleWeatherUpdate,
      onError: function(err) {
        console.log('Pebblescope weather plugin error: ' + JSON.stringify(err));
        refreshFallbackSunTimes();
      }
    });
  } catch (e) {
    console.log('Pebblescope subscribeToSource failed: ' + e);
    refreshFallbackSunTimes();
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
    '<label class="row"><span>Auto Day / Night (Sunrise–Sunset)</span><input type="checkbox" id="autonight" ' + chk(s.autoDayNight) + '></label>' +
    '<label class="lbl" for="nthemesel">Night Theme (after sunset)</label>' +
    '<select id="nthemesel">' +
    '<option value="2" ' + sel(s.nightThemeId, 2) + '>Stealth Night (Dark)</option>' +
    '<option value="3" ' + sel(s.nightThemeId, 3) + '>Navy Cockpit (Dark Blue)</option>' +
    '<option value="0" ' + sel(s.nightThemeId, 0) + '>Vintage Mint</option>' +
    '<option value="1" ' + sel(s.nightThemeId, 1) + '>Classic Panda</option>' +
    '<option value="4" ' + sel(s.nightThemeId, 4) + '>Caution Yellow</option>' +
    '</select>' +
    '<p class="note">Uses your selected Color Theme from sunrise to sunset, and switches to your Night Theme after sunset (via Pebble Weather Plugin or local sun times).</p>' +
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
    'autoDayNight:document.getElementById("autonight").checked,' +
    'nightThemeId:parseInt(document.getElementById("nthemesel").value,10),' +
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
  if (typeof Pebble.subscribeToSource !== 'function') {
    refreshFallbackSunTimes();
  }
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
      sendWeatherAndSunIfChanged(true, null, null);
    }
    if (cfg.autoDayNight && !hasPluginSun) {
      refreshFallbackSunTimes();
    }
  } catch (err) {
    console.log('Pebblescope config parse error: ' + err);
  }
});
