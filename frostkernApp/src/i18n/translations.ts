// Every piece of text in the app, per language.
// English is the reference: the other languages must have the same keys.
const en = {
  // Tabs
  tabDashboard: "Dashboard",
  tabGraph: "Graphs",
  tabEdit: "Edit",
  tabMore: "More",

  // Sensors
  temperatureIn: "Inlet temp",
  temperatureOut: "Outlet temp",
  flowRateIn: "Inlet flow",
  flowRateOut: "Outlet flow",
  acAirOut: "A/C air out",
  batteryIn: "Inlet battery",
  batteryOut: "Outlet battery",

  // Engine state
  engineState: "Engine state",
  engineNormal: "Normal",
  engineWarning: "Warning",
  engineOverheat: "Overheat",
  engineAllOk: "All temperatures within limits",

  // Live data
  liveConnecting: "Connecting…",
  liveOk: "Live",
  liveUpdated: "updated {seconds} s ago",
  liveBridgeOffline: "Bridge offline: showing last known values",
  liveError: "Can't reach the database",
  liveOffline: "Offline",
  liveErrorShort: "Error",

  // Dashboard sections
  waterLoop: "Water loop",
  acSection: "Air conditioning",
  deltaT: "ΔT {temp} °C",
  batterySection: "Target batteries",
  batteryEstimate: "~{pct} % (est.)",

  // Graphs
  graphWindow: "Last {min} min",
  graphWaiting: "Waiting for readings…",

  // Edit
  ac: "AC",
  on: "On",
  off: "Off",
  acAir: "air {temp} °C",
  acAirUnknown: "no air reading",
  radiatorAuto: "Radiator fan (always AUTO)",
  radiatorNow: "Running at {pct} %",
  radiatorDisabled: "AUTO off",
  radiatorCool: "below T on",
  radiatorRegulating: "regulating",
  radiatorNoInput: "no fresh target reading: forced 100 %",
  radiatorBench: "bench test",
  tOff: "Radiator off at",
  tOn: "Radiator on at",
  tFull: "Radiator 100 % at",
  minPct: "Minimum radiator speed",
  sendThresholds: "Send thresholds",
  cfgLoading: "Loading saved settings…",
  cfgSending: "Sending to the controller…",
  cfgApplied: "Applied by the controller",
  cfgRejected: "Rejected by the controller (code {code})",
  cfgTimeout: "The controller didn't apply it yet; still retrying",
  cfgBridgeOffline: "Bridge offline: it will be sent when it reconnects",
  cfgSaveFailed: "Couldn't save",
  errNumber: "Enter a number",
  errRange: "Must be between {min} and {max} °C",
  errPercent: "Whole number from 1 to 100",
  errOnAboveOff: "Must be above “off”",
  errFullAboveOn: "Must be above “on”",
  pumpFlowRate: "Pump flow rate",
  radiatorFan: "Radiator fan",
  alwaysAuto: "Always AUTO",
  acFan: "A/C fan",
  thresholds: "Radiator thresholds",
  thresholdsHint: "Follows the inlet temperature (target FC28).",
  pump: "Pump",
  pumpHint: "Display only: the pump always runs.",

  // More
  appearance: "Appearance",
  themeSystem: "System",
  themeLight: "Light",
  themeDark: "Dark",
  language: "Language",
  preferences: "Preferences",
  about: "Cooling monitor for the FrostKern test bench.",
};

export type TranslationKey = keyof typeof en;

const es: Record<TranslationKey, string> = {
  tabDashboard: "Panel",
  tabGraph: "Gráficas",
  tabEdit: "Editar",
  tabMore: "Más",

  temperatureIn: "Temp. entrada",
  temperatureOut: "Temp. salida",
  flowRateIn: "Flujo entrada",
  flowRateOut: "Flujo salida",
  acAirOut: "Aire salida A/C",
  batteryIn: "Batería entrada",
  batteryOut: "Batería salida",

  engineState: "Estado del motor",
  engineNormal: "Normal",
  engineWarning: "Advertencia",
  engineOverheat: "Sobrecalentado",
  engineAllOk: "Todas las temperaturas dentro del límite",

  liveConnecting: "Conectando…",
  liveOk: "En vivo",
  liveUpdated: "actualizado hace {seconds} s",
  liveBridgeOffline: "Puente desconectado: últimos valores conocidos",
  liveError: "No se puede conectar a la base de datos",
  liveOffline: "Sin conexión",
  liveErrorShort: "Error",

  waterLoop: "Circuito de agua",
  acSection: "Aire acondicionado",
  deltaT: "ΔT {temp} °C",
  batterySection: "Baterías de los objetivos",
  batteryEstimate: "~{pct} % (est.)",

  graphWindow: "Últimos {min} min",
  graphWaiting: "Esperando lecturas…",

  ac: "A/C",
  on: "Encendido",
  off: "Apagado",
  acAir: "aire {temp} °C",
  acAirUnknown: "sin lectura de aire",
  radiatorAuto: "Ventilador del radiador (siempre AUTO)",
  radiatorNow: "Girando al {pct} %",
  radiatorDisabled: "AUTO apagado",
  radiatorCool: "debajo de T encendido",
  radiatorRegulating: "regulando",
  radiatorNoInput: "sin lectura reciente del objetivo: 100 % forzado",
  radiatorBench: "prueba de banco",
  tOff: "Radiador se apaga a",
  tOn: "Radiador enciende a",
  tFull: "Radiador al 100 % a",
  minPct: "Velocidad mínima del radiador",
  sendThresholds: "Enviar umbrales",
  cfgLoading: "Cargando la configuración guardada…",
  cfgSending: "Enviando al controlador…",
  cfgApplied: "Aplicado por el controlador",
  cfgRejected: "Rechazado por el controlador (código {code})",
  cfgTimeout: "El controlador aún no lo aplica; se sigue reintentando",
  cfgBridgeOffline: "Puente desconectado: se enviará al reconectar",
  cfgSaveFailed: "No se pudo guardar",
  errNumber: "Escribe un número",
  errRange: "Debe estar entre {min} y {max} °C",
  errPercent: "Número entero de 1 a 100",
  errOnAboveOff: "Debe ser mayor que “apagado”",
  errFullAboveOn: "Debe ser mayor que “encendido”",
  pumpFlowRate: "Caudal de la bomba",
  radiatorFan: "Ventilador del radiador",
  alwaysAuto: "Siempre AUTO",
  acFan: "Ventilador del A/C",
  thresholds: "Umbrales del radiador",
  thresholdsHint: "Sigue la temperatura de entrada (objetivo FC28).",
  pump: "Bomba",
  pumpHint: "Solo informativo: la bomba siempre está encendida.",

  appearance: "Apariencia",
  themeSystem: "Sistema",
  themeLight: "Claro",
  themeDark: "Oscuro",
  language: "Idioma",
  preferences: "Preferencias",
  about: "Monitor de enfriamiento del banco de pruebas FrostKern.",
};

export const translations = { en, es };

export type Language = keyof typeof translations;

// Shown in the language picker, each in its own language.
export const LANGUAGE_NAMES: Record<Language, string> = {
  en: "English",
  es: "Español",
};
