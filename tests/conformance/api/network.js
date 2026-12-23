const outcome = promise => promise.then(response => response.status, error => `${error.name}: ${error.message}`);

const FAILED = 'TypeError: Network request failed';

function socketEvents(url) {
  return new Promise(resolve => {
    const events = [];
    const socket = new WebSocket(url);
    socket.onopen = () => events.push('open');
    socket.onerror = () => events.push('error');
    socket.onclose = event => resolve([...events, `close ${event.code}`]);
  });
}

// `endpoints.offline` is an address where nothing listens until the test sees
// `wentOffline`.
export const networkChecks = (expect, until, endpoints, state) => ({
  async refusedConnections() {
    expect('fetch from a closed port', await outcome(fetch(endpoints.offline)), FAILED);
    expect('WebSocket to a closed port', await socketEvents(endpoints.offline.replace('http', 'ws')), ['error', 'close 1006']);
  },
  async resetConnection() {
    expect('fetch cut by a TCP reset', await outcome(fetch(endpoints.http + '/reset')), FAILED);
  },
  async untrustedCertificate() {
    expect('fetch from a server with an unknown certificate', await outcome(fetch(endpoints.https)), FAILED);
  },
  async slowServer() {
    expect('fetch from a slow server', await outcome(fetch(endpoints.http + '/slow?seconds=1')), 200);
    const abort = new AbortController();
    setTimeout(() => abort.abort(), 100);
    expect('fetch aborted while the server is slow', await outcome(fetch(endpoints.http + '/slow?seconds=1', {signal: abort.signal})), 'AbortError: Aborted');
  },
  async offlineThenOnline() {
    state.wentOffline = true;
    let status;
    await until('the server to come back', async () => {
      status = await outcome(fetch(endpoints.offline));
      return status !== FAILED;
    });
    expect('fetch once the server is back', status, 200);
  },
});
