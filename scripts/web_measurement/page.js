// Times every animation frame from the page: when it ran, and how long the game held the main thread.
const webMeasurement = {
  started: [],
  held: [],
  mountedAt: 0,
  mounted() {
    this.mountedAt = performance.now();
    this.started = [];
    this.held = [];
  },
  finish() {
    const {started, held, mountedAt, renderer} = this;
    const entries = performance.getEntriesByType('resource').map(({name, startTime, responseEnd}) => ({name: name.split('/').pop(), startTime, responseEnd}));
    const memory = performance.memory ? performance.memory.usedJSHeapSize : 0;
    fetch('/measured', {method: 'POST', body: JSON.stringify({mountedAt, renderer, started, held, entries, memory})}).then(() => console.log('WEB_FINISHED'));
  },
};
const requestFrame = window.requestAnimationFrame.bind(window);
window.requestAnimationFrame = callback =>
  requestFrame(time => {
    const start = performance.now();
    callback(time);
    webMeasurement.started.push(start);
    webMeasurement.held.push(performance.now() - start);
  });
const getContext = HTMLCanvasElement.prototype.getContext;
HTMLCanvasElement.prototype.getContext = function (...arguments_) {
  const context = getContext.apply(this, arguments_);
  const info = context && context.getExtension && context.getExtension('WEBGL_debug_renderer_info');
  if (info) {
    webMeasurement.renderer = context.getParameter(info.UNMASKED_RENDERER_WEBGL);
  }
  return context;
};
