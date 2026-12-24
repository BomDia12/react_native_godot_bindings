import {Image} from 'react-native';
import RCTNetworking from 'react-native/Libraries/Network/RCTNetworking';

export async function runHTTPChecks(base, https) {
  const evidence = [];
  const check = (condition, name) => {if (!condition) {throw new Error(name);} evidence.push(name);};
  const fetchText = async (path, options) => (await fetch(base + path, options)).text();
  const binary = await fetchText('/binary');
  check(binary === 'A\0B\ufffd', 'binary UTF-8 preserves NUL and replacement');
  await new Promise((resolve, reject) => {
    const xhr = new XMLHttpRequest(); xhr.open('GET', base + '/binary'); xhr.responseType = 'blob';
    xhr.onload = () => {
      try {check(xhr.response.type === 'application/octet-stream', 'XHR Blob preserves response MIME type'); xhr.response.close(); resolve();}
      catch (error) {reject(error);}
    };
    xhr.onerror = reject; xhr.send();
  });
  const failureStatus = await fetch(base + '/status/404');
  check(failureStatus.status === 404 && !failureStatus.ok, 'HTTP status remains a response');
  check(await fetchText('/compressed') === 'compressed\0payload', 'engine gzip decompression');
  check(await fetchText('/compressed/trailing') === 'compressed\0payload', 'bytes after a gzip stream are ignored');
  const limit = 8 * 1024 * 1024;
  check((await fetchText('/compressed/large?bytes=' + limit)).length === limit, 'gzip body of the largest size');
  check((await fetchText('/compressed/deflate?bytes=300000')).length === 300000, 'deflate decompression');
  const failure = path => new Promise(resolve => {
    const xhr = new XMLHttpRequest();
    xhr.open('GET', base + path);
    xhr.onload = () => resolve('none');
    xhr.onerror = () => resolve(xhr._response);
    xhr.send();
  });
  for (const [path, expected] of [
    ['/compressed/large?bytes=' + (limit + 1), 'HTTP body exceeds configured limit'],
    ['/large?bytes=' + (limit + 1), 'HTTP body exceeds configured limit'],
    ['/compressed/corrupt', 'The HTTP body could not be decompressed'],
    ['/chunked?truncated', 'The HTTP connection closed before the response ended'],
    ['/redirect-loop', 'HTTP redirect limit exceeded'],
  ]) {
    const message = await failure(path);
    check(message === expected, `${path} fails: ${message}`);
  }
  check(await fetchText('/chunked') === 'first ' + 'x'.repeat(200000) + ' last', 'chunked body with a trailer');
  check((await fetchText('/until-close')).length === 200000, 'body that ends with its connection');
  check((await (await fetch(https + '/until-close')).text()).length === 200000, 'TLS body that ends with its connection');
  for (const [path, method, expected] of [['/binary', 'HEAD', 200], ['/chunked', 'HEAD', 200], ['/status/204', 'GET', 204], ['/status/304', 'GET', 304], ['/status/302', 'GET', 302]]) {
    const response = await fetch(base + path, {method});
    check(response.status === expected && await response.text() === (expected === 302 ? 'status' : ''), `${method} ${path} body`);
  }
  check((await fetch(base + '/binary', {method: 'HEAD'})).headers.get('content-length') === '4', 'HEAD keeps the headers');
  const sent = async headers => JSON.parse(await fetchText('/headers', {headers})).map(([name, value]) => [name.toLowerCase(), value]);
  const values = (headers, name) => headers.filter(header => header[0] === name).map(header => header[1]).join('|');
  const plain = await sent({});
  check(values(plain, 'accept-encoding') === 'gzip, deflate' && values(plain, 'user-agent').startsWith('GodotEngine/'), 'default request headers');
  const custom = await sent({'accept-encoding': 'identity', 'User-Agent': 'fixture'});
  check(values(custom, 'accept-encoding') === 'identity' && values(custom, 'user-agent') === 'fixture', 'custom request headers replace the defaults');
  const cookies = (await fetch(base + '/set-cookies')).headers.get('set-cookie');
  check(cookies === 'a=one; Path=/, b=two; Path=/; Max-Age=60', 'repeated response headers keep their order');
  check(await fetchText('/redirect-echo?status=307', {method: 'POST', body: 'kept'}) === 'kept', '307 repeats the request body');
  check(await fetchText('/redirect-echo?status=302', {method: 'POST', body: 'dropped'}) === '', '302 turns POST into GET');
  check(await fetchText('?x=1') === 'fixture', 'query without a path');
  const view = new Uint8Array([9, 65, 0, 66, 9]);
  const echoed = await fetchText('/echo', {method: 'POST', body: view.subarray(1, 4)});
  check(echoed === 'A\0B', 'ArrayBufferView byte offsets');
  const blob = new Blob(['a\0b', new Blob(['cd'])]);
  const slice = blob.slice(1, 4);
  const reader = new FileReader();
  const read = value => new Promise((resolve, reject) => {
    reader.onload = () => resolve(reader.result); reader.onerror = reject; reader.readAsText(value);
  });
  check(await read(slice) === '\0bc', 'Blob parts and slices');
  const shared = new Blob(['shared']);
  const sharedSlice = shared.slice(1);
  const copied = new Blob([shared]);
  sharedSlice.close();
  check(await read(shared) === 'shared' && await read(copied) === 'shared', 'slice close preserves live sibling and independent Blob copy');
  shared.close(); copied.close();
  const parent = new Blob(['siblings']);
  const sibling = parent.slice(1, 5);
  parent.close();
  check(await read(sibling) === 'ibli', 'parent close preserves live slice');
  sibling.close();
  let surrogateRejected = false;
  try {new Blob(['a\ud800b\udc00']);} catch (error) {surrogateRejected = error instanceof URIError;}
  check(surrogateRejected, 'Blob lone surrogates are rejected like upstream React Native');
  check(await fetchText('/echo', {method: 'POST', body: 'a\ud800b\udc00'}) === 'a\ufffdb\ufffd', 'HTTP lone surrogates use replacement UTF-8');
  const closingUpload = new Blob(['closed\0upload']);
  const closingRequest = fetchText('/echo', {method: 'POST', body: closingUpload});
  closingUpload.close();
  check(await closingRequest === 'closed\0upload', 'queued Blob upload pins closed source');
  const closingPart = new Blob(['closed\0part']);
  const closingForm = new FormData();
  closingForm.append('body', closingPart);
  const closingMultipart = fetchText('/echo', {method: 'POST', body: closingForm});
  closingPart.close();
  check((await closingMultipart).includes('closed\0part'), 'queued multipart upload pins closed source');
  const form = new FormData();
  form.append('label', 'hello');
  form.append('file', {uri: 'res://assets/item.png', name: 'item.png', type: 'image/png'});
  form.append('body', blob);
  const multipart = await fetchText('/echo', {method: 'POST', body: form});
  check(multipart.includes('name="label"') && multipart.includes('filename="item.png"') && multipart.includes('a\0bcd'), 'native multipart strings local files and Blob');
  check(await new Promise(resolve => RCTNetworking.clearCookies(resolve)) === false, 'no cookie store to clear');
  await fetch(base + '/set-cookies', {credentials: 'include'});
  check(await fetchText('/cookies', {credentials: 'include'}) === '', 'responses store no cookies');
  check(await fetchText('/cookies', {headers: {Cookie: 'manual=one'}}) === 'manual=one', 'an explicit Cookie header is sent');
  const redirected = await fetch(base + '/redirect', {credentials: 'include'});
  check(redirected.url === base + '/cookies' && await redirected.text() === '', 'redirect final URL sends no stored cookie');
  const queryRedirect = await fetch(base + '/nested/query-redirect?old=1');
  check(queryRedirect.url === base + '/nested/query-redirect?page=2' && await queryRedirect.text() === 'query redirect passed', 'query-only redirect preserves current path');
  check(await fetchText('/relative-redirect') === 'A\0B\ufffd', 'root relative redirect has one leading slash');
  for (const [location, expected] of [
    ['?page=2', '/foo/bar?page=2'],
    ['next', '/foo/next'],
    ['next#section', '/foo/next#section'],
    ['../next', '/next'],
    ['./next?query=/../value', '/foo/next?query=/../value'],
    ['/a/../b//c', '/b//c'],
    ['/.', '/'],
    ['/..', '/'],
    ['%2e%2e/next', '/foo/%2e%2e/next'],
    [base.replace('http:', '') + '/a', '/a'],
    [base + '?x=1', '/?x=1'],
  ]) {
    const followed = await fetch(base + '/foo/bar?redirect-to=' + encodeURIComponent(location));
    check(followed.url === base + expected && await followed.text() === 'fixture', `redirect to ${location} answered ${followed.url}`);
  }
  const rejects = async url => {
    try {await fetch(url);} catch (error) {return true;}
    return false;
  };
  check(await rejects(base + '/foo?redirect-to=mailto:other.test'), 'a redirect away from HTTP rejects fetch');
  for (let i = 0; i < 20; i++) {
    check(await rejects('http://localhost:invalid'), 'a request that cannot start rejects fetch');
  }
  await new Promise((resolve, reject) => {
    const xhr = new XMLHttpRequest();
    const states = [];
    xhr.onreadystatechange = () => states.push(xhr.readyState);
    xhr.open('GET', base + '/binary');
    xhr.onload = () => { try {check(xhr.responseText === 'A\0B\ufffd' && states.includes(2) && states.includes(3) && states.at(-1) === 4, 'complete XHR response data completion ordering'); resolve();} catch (error) {reject(error);} };
    xhr.onerror = reject; xhr.send();
  });
  await new Promise((resolve, reject) => {
    const xhr = new XMLHttpRequest(); xhr.open('GET', base + '/slow?seconds=1'); xhr.timeout = 50;
    xhr.ontimeout = () => {evidence.push('native timeout'); resolve();}; xhr.onload = () => reject(new Error('timeout did not expire')); xhr.onerror = reject; xhr.send();
  });
  await new Promise((resolve, reject) => {
    const xhr = new XMLHttpRequest(); xhr.open('GET', base + '/slow?seconds=1'); xhr.onabort = () => {evidence.push('queued abort'); resolve();}; xhr.onload = () => reject(new Error('aborted request loaded')); xhr.send(); xhr.abort();
  });
  const canceled = new FileReader();
  const cancelBlob = new Blob(['cancel'.repeat(300000)]);
  let abortCount = 0;
  canceled.onabort = () => {abortCount++;};
  canceled.readAsText(cancelBlob); canceled.abort(); cancelBlob.close();
  await new Promise(resolve => setTimeout(resolve, 0));
  check(abortCount === 1 && canceled.result == null, 'FileReader abort releases native pin');
  const objectBlob = new Blob(['URL\0bytes']);
  const objectURL = URL.createObjectURL(objectBlob);
  check(await (await fetch(objectURL)).text() === 'URL\0bytes', 'object URL reads its Blob');
  objectBlob.close();
  let released = false;
  try {await fetch(objectURL);} catch (error) {released = true;}
  check(released, 'object URL of a closed Blob rejects fetch');
  const parallel = await Promise.all(Array.from({length: 12}, () => fetchText('/binary')));
  check(parallel.every(value => value === 'A\0B\ufffd'), 'bounded pool queued reuse');
  const icon = base + '/icon.png';
  const size = await Image.getSize(icon);
  check(size.width === 24 && size.height === 24, 'shared native image size transport');
  check(await Image.prefetch(icon), 'shared image prefetch');
  const privateSize = await Image.getSizeWithHeaders(icon, {Authorization: 'Bearer fixture'});
  check(privateSize.width === 24, 'credentialed image request is isolated');
  check(await (await fetch(https + '/binary')).text() === 'A\0B\ufffd', 'verified fixture TLS');
  blob.close(); slice.close();
  const large = new Blob(['x'.repeat(17 * 1024 * 1024 + 7)]);
  check((await read(large)).length === 17 * 1024 * 1024 + 7, 'Blob reads exceed 16 MiB without codec expansion');
  large.close();
  for (let i = 0; i < 24; i++) {await fetchText('/binary');}
  return evidence;
}

export async function runSocketChecks(url, applyUpdate) {
  const extra = [];
  await new Promise((resolve, reject) => {
    const opening = new WebSocket(url, ['fixture']);
    let closes = 0;
    opening.onclose = () => {closes++; setTimeout(() => {if (closes === 1) {extra.push('close before open once'); resolve();} else {reject(new Error('duplicate early close'));}}, 0);};
    opening.onerror = () => {};
    opening.close(1000, 'early');
  });
  for (const [code, reason] of [[2000, undefined], [1000, 'x'.repeat(124)]]) {
    await new Promise((resolve, reject) => {
      const invalid = new WebSocket(url, ['fixture']);
      invalid.onopen = () => {
        try {invalid.close(code, reason);} catch (error) {invalid.send('unclean'); return;}
        reject(new Error('invalid close accepted'));
      };
      invalid.onclose = resolve;
      invalid.onerror = () => {};
    });
  }
  extra.push('invalid close code and UTF-8 reason');

  await new Promise((resolve, reject) => {
    const flood = new WebSocket(url, ['fixture']);
    let messages = 0;
    flood.onopen = () => flood.send('flood');
    flood.onerror = reject;
    flood.onmessage = event => {
      if (event.data !== String(messages++)) {reject(new Error('flood ordering')); return;}
      if (messages === 300) {flood.close(1000, 'drained');}
      else if (messages % 32 === 0) {flood.send('ack');}
    };
    flood.onclose = () => {if (messages === 300) {extra.push('bounded flood backpressure and message limit'); resolve();} else {reject(new Error('flood dropped messages'));}};
  });
  // A socket that fails reports one error and one close, whether it never
  // connected, was refused, or received more than it accepts.
  for (const [address, name] of [['ws://127.0.0.1:1', 'unreachable'], [url + '/refused', 'refused'], [url, 'oversized']]) {
    const seen = await new Promise(resolve => {
      const events = [];
      const failing = new WebSocket(address, ['fixture']);
      failing.onopen = () => failing.send('oversized');
      failing.onmessage = () => events.push('message');
      failing.onerror = () => events.push('error');
      failing.onclose = () => {events.push('close'); setTimeout(() => resolve(events.join()), 100);};
    });
    if (seen !== 'error,close') {throw new Error(`the ${name} socket reported ${seen}`);}
    extra.push(`${name} socket fails once`);
  }
  await new Promise((resolve, reject) => {
    const greeted = new WebSocket(url + '/greeting', ['fixture']);
    let opened = false;
    greeted.onopen = () => {opened = true;};
    greeted.onerror = reject;
    greeted.onmessage = event => {
      if (!opened || event.data !== 'hello') {reject(new Error('a message arrived before open')); return;}
      extra.push('open precedes the first message'); greeted.close(1000); resolve();
    };
  });
  await new Promise((resolve, reject) => {
    const broken = new WebSocket(url, ['fixture']);
    let closes = 0;
    broken.onopen = () => broken.send('unclean');
    broken.onerror = () => {};
    broken.onclose = event => {if (++closes === 1 && event.code === 1006) {extra.push('unclean close'); resolve();} else {reject(new Error('invalid unclean close'));}};
  });
  return new Promise((resolve, reject) => {
    const socket = new WebSocket(url, ['fixture']);
    socket.binaryType = 'arraybuffer';
    const evidence = [...extra];
    let messages = 0;
    socket.onopen = () => {
      if (socket.protocol !== 'fixture') {reject(new Error('subprotocol was not negotiated')); return;}
      evidence.push('native subprotocol'); socket.send('echo\ud800');
    };
    socket.onerror = () => reject(new Error('socket failed'));
    socket.onmessage = async event => {
      try {
        messages++;
        if (messages === 1) {
          if (event.data !== 'echo\ufffd') {throw new Error('native text echo');}
          evidence.push('native text lone surrogate replacement'); socket.send(new Uint8Array([9, 65, 0, 66, 9]).subarray(1, 4));
        } else if (messages === 2) {
          const bytes = new Uint8Array(event.data);
          if (bytes.length !== 3 || bytes[0] !== 65 || bytes[1] !== 0 || bytes[2] !== 66) {throw new Error('native binary echo');}
          evidence.push('native binary offsets NUL'); socket.send('updates');
        } else {
          await applyUpdate(JSON.parse(event.data)); evidence.push('network enters Godot authority'); socket.close(1000, 'done');
        }
      } catch (error) {socket.close(); reject(error);}
    };
    socket.onclose = event => {
      if (messages !== 3 || event.code !== 1000) {reject(new Error('clean close did not complete: ' + JSON.stringify({messages, code: event.code}))); return;}
      evidence.push('clean close'); resolve(evidence);
    };
  });
}

export function runLowFPSDownload(base) {
  return new Promise((resolve, reject) => {
    const xhr = new XMLHttpRequest();
    xhr.open('GET', base + '/large?bytes=2097152');
    xhr.timeout = 1500;
    xhr.onload = () => xhr.status === 200 && xhr.responseText.length === 2097152 ? resolve(true) : reject(new Error('Low FPS download was incomplete'));
    xhr.onerror = () => reject(new Error('Low FPS download failed'));
    xhr.ontimeout = () => reject(new Error('Low FPS download exceeded its deadline'));
    xhr.send();
  });
}
