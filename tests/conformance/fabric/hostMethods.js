const called = new Set();
const ui = new Proxy(global.nativeFabricUIManager, {
  get(manager, name) {
    called.add(name);
    return manager[name];
  },
});

const failures = [];
const events = [];
const handles = {};
const nodes = {};
let rootTag;
let nextTag = 90002;

function expect(label, actual, expected) {
  if (JSON.stringify(actual) !== JSON.stringify(expected)) {
    failures.push(`${label} gave ${JSON.stringify(actual)}, expected ${JSON.stringify(expected)}`);
  }
}

// A nativeID gives a view a control, so the flattened view goes without one.
function create(name, props, viewName = 'RCTView') {
  handles[name] = {name};
  nodes[name] = ui.createNode(nextTag, viewName, rootTag, props, handles[name]);
  handles[name].tag = nextTag;
  nextTag += 2;
}

function commit(...names) {
  const children = ui.createChildSet(rootTag);
  names.forEach(name => ui.appendChildToSet(children, nodes[name]));
  ui.completeRoot(rootTag, children);
}

function results(method, ...args) {
  let given = null;
  ui[method](...args, (...values) => (given = values));
  return given;
}

function handleAt(node, x, y) {
  return results('findNodeAtPoint', node, x, y)[0]?.name ?? null;
}

const steps = {
  // `mounted` paints, so it gets a control; `flattened` only lays out, so its
  // painted child `leaf` mounts inside `mounted`.
  mount(tag) {
    rootTag = tag;
    ui.registerEventHandler((_handle, name) => events.push([name, ui.unstable_getCurrentEventPriority()]));
    create('leaf', {nativeID: 'leaf', width: 20, height: 10, margin: 5, backgroundColor: 0xff0000ff});
    create('flattened', {width: 40, height: 30, margin: 5});
    create('mounted', {nativeID: 'mounted', position: 'absolute', left: 10, top: 20, width: 100, height: 80, backgroundColor: 0xffff0000});
    create('content', {nativeID: 'content', width: 100, height: 400, backgroundColor: 0xff00ff00});
    create('scroll', {nativeID: 'scroll', position: 'absolute', left: 10, top: 120, width: 100, height: 100}, 'RCTScrollView');
    create('unmounted', {nativeID: 'unmounted', position: 'absolute', left: 200, top: 0, width: 50, height: 50, backgroundColor: 0xffffffff});
    ui.appendChild(nodes.flattened, nodes.leaf);
    ui.appendChild(nodes.mounted, nodes.flattened);
    ui.appendChild(nodes.scroll, nodes.content);
    commit('mounted', 'scroll', 'unmounted');
  },

  unmount() {
    commit('mounted', 'scroll');
  },

  measure() {
    expect('measure(mounted)', results('measure', nodes.mounted), [10, 20, 100, 80, 10, 20]);
    expect('measure(flattened)', results('measure', nodes.flattened), [5, 5, 40, 30, 15, 25]);
    expect('measure(unmounted)', results('measure', nodes.unmounted), [0, 0, 0, 0, 0, 0]);
    expect('measureInWindow(mounted)', results('measureInWindow', nodes.mounted), [40, 60, 100, 80]);
    expect('measureInWindow(flattened)', results('measureInWindow', nodes.flattened), [45, 65, 40, 30]);
    expect('measureInWindow(unmounted)', results('measureInWindow', nodes.unmounted), [0, 0, 0, 0]);
    expect('getBoundingClientRect(mounted)', ui.getBoundingClientRect(nodes.mounted, true), [40, 60, 100, 80]);
    expect('getBoundingClientRect(flattened)', ui.getBoundingClientRect(nodes.flattened, true), [45, 65, 40, 30]);
    expect('getBoundingClientRect(unmounted)', ui.getBoundingClientRect(nodes.unmounted, true), [0, 0, 0, 0]);
    const relativeTo = (node, ancestor) => {
      let outcome = null;
      ui.measureLayout(node, ancestor, () => (outcome = 'failed'), (...frame) => (outcome = frame));
      return outcome;
    };
    expect('measureLayout(flattened, mounted)', relativeTo(nodes.flattened, nodes.mounted), [5, 5, 40, 30]);
    expect('measureLayout(leaf, mounted)', relativeTo(nodes.leaf, nodes.mounted), [10, 10, 20, 10]);
    expect('getRelativeLayoutMetrics(leaf, mounted)', ui.getRelativeLayoutMetrics(nodes.leaf, nodes.mounted), {left: 10, top: 10, width: 20, height: 10});
    expect('measureLayout(unmounted, mounted)', relativeTo(nodes.unmounted, nodes.mounted), 'failed');
  },

  find() {
    const found = name => ui.findShadowNodeByTag_DEPRECATED(handles[name].tag);
    expect('findShadowNodeByTag(mounted)', results('measure', found('mounted')), [10, 20, 100, 80, 10, 20]);
    expect('findShadowNodeByTag(flattened)', results('measure', found('flattened')), [5, 5, 40, 30, 15, 25]);
    expect('findShadowNodeByTag(unmounted)', found('unmounted'), null);
    expect('findNodeAtPoint on the leaf', handleAt(nodes.mounted, 25, 35), 'leaf');
    expect('findNodeAtPoint on the flattened view', handleAt(nodes.mounted, 50, 50), 'flattened');
    expect('findNodeAtPoint on the mounted view', handleAt(nodes.mounted, 105, 95), 'mounted');
    expect('findNodeAtPoint outside', handleAt(nodes.mounted, 150, 35), null);
    const position = (node, other) => ui.compareDocumentPosition(nodes[node], nodes[other]);
    expect('compareDocumentPosition(mounted, mounted)', position('mounted', 'mounted'), 0);
    expect('compareDocumentPosition(mounted, unmounted)', position('mounted', 'unmounted'), 1);
    expect('compareDocumentPosition(scroll, mounted)', position('scroll', 'mounted'), 2);
    expect('compareDocumentPosition(mounted, scroll)', position('mounted', 'scroll'), 4);
    expect('compareDocumentPosition(flattened, mounted)', position('flattened', 'mounted'), 10);
    expect('compareDocumentPosition(mounted, flattened)', position('mounted', 'flattened'), 20);
  },

  priorities() {
    expect('unstable_DiscreteEventPriority', ui.unstable_DiscreteEventPriority, 1);
    expect('unstable_ContinuousEventPriority', ui.unstable_ContinuousEventPriority, 2);
    expect('unstable_DefaultEventPriority', ui.unstable_DefaultEventPriority, 0);
    expect('unstable_IdleEventPriority', ui.unstable_IdleEventPriority, 3);
    expect('unstable_getCurrentEventPriority outside an event', ui.unstable_getCurrentEventPriority(), 0);
  },

  // Reach no view, so they must neither throw nor change one.
  ignored() {
    for (const name of ['mounted', 'flattened', 'unmounted']) {
      ui.setIsJSResponder(nodes[name], true, true);
      ui.setIsJSResponder(nodes[name], false, false);
      ui.sendAccessibilityEvent(nodes[name], 'focus');
    }
    ui.dispatchCommand(nodes.flattened, 'focus', []);
    ui.dispatchCommand(nodes.unmounted, 'focus', []);
    ui.setNativeProps(nodes.unmounted, {opacity: 0.5});
  },

  command() {
    ui.dispatchCommand(nodes.scroll, 'scrollTo', [0, 50, false]);
  },

  nativeProps() {
    ui.setNativeProps(nodes.mounted, {opacity: 0.5});
    ui.setNativeProps(nodes.flattened, {backgroundColor: 0xff00ffff});
  },

  cloneProps() {
    nodes.mounted = ui.cloneNodeWithNewProps(nodes.mounted, {width: 120, transform: [{translateX: 50}]});
    nodes.unmounted = ui.cloneNodeWithNewProps(nodes.unmounted, {width: 60});
    commit('mounted', 'scroll', 'unmounted');
    expect('measure after cloneNodeWithNewProps', results('measure', nodes.mounted).slice(0, 4), [10, 20, 120, 80]);
    expect('getBoundingClientRect of a translated view', ui.getBoundingClientRect(nodes.mounted, true), [90, 60, 120, 80]);
    expect('findNodeAtPoint in a translated view', handleAt(nodes.mounted, 75, 35), 'leaf');
    expect('findNodeAtPoint where a translated view was', handleAt(nodes.mounted, 25, 35), null);
  },

  cloneChildren() {
    nodes.flattened = ui.cloneNodeWithNewChildrenAndProps(nodes.flattened, [nodes.leaf], {margin: 15});
    nodes.mounted = ui.cloneNodeWithNewChildren(nodes.mounted, [nodes.flattened]);
    nodes.scroll = ui.cloneNodeWithNewChildren(nodes.scroll, []);
    commit('mounted', 'scroll');
    expect('measure after cloneNodeWithNewChildrenAndProps', results('measure', nodes.flattened).slice(0, 4), [15, 15, 40, 30]);
  },

  animate() {
    ui.configureNextLayoutAnimation(
      {duration: 200, update: {type: 'linear'}},
      () => events.push(['layoutAnimationEnd', 0]),
      () => failures.push('configureNextLayoutAnimation failed'),
    );
    nodes.mounted = ui.cloneNodeWithNewProps(nodes.mounted, {width: 200});
    commit('mounted', 'scroll');
  },
};

global.__fabricHostMethods = {
  run: (step, ...args) => {
    try {
      steps[step](...args);
    } catch (error) {
      failures.push(`${step} threw ${error}`);
    }
    return failures.splice(0);
  },
  events: () => events,
  called: () => [...called],
};
