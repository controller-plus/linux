// Connection details and Report a problem say what is true on Linux: /dev/uinput is the shared D1
// code with Linux's own steps, and the session line says whether live typing and app-following
// deck pages work (both need X11).
import './support/reserved-ports.mjs';
import test from 'node:test';
import assert from 'node:assert/strict';
import { diagnosticSnapshot, problemReport, codeInfo, sessionLine, PROBLEM_CODES } from '../runtime/diagnostics.mjs';

test('Linux: /dev/uinput is D1 with Linux steps; the session says whether live typing and app pages work', () => {
  assert.equal(PROBLEM_CODES.uinput, 'D1');
  assert.equal(codeInfo('D1', 'Linux').action, 'Allow your user account to use /dev/uinput (the studio shows the commands), then reopen Controller+.');
  assert.equal(codeInfo('D2', 'Linux').action, 'Allow your user account to use /dev/uinput (the studio shows the commands), then reopen Controller+. Or choose keys for those buttons.');
  const backend = { os: 'Linux', phase: 'ready', gamepadAvailable: false, systemAvailable: false, systemEnabled: false, textInput: false, frontAppSupported: false };
  const players = [{ id: 'p1', connected: true, approved: true, inputProblem: { code: 'uinput' }, mode: 'gamepad', app: { platform: 'web', version: '1.13.0' } }];
  const d = diagnosticSnapshot({ backend, players, platform: 'linux', env: { XDG_SESSION_TYPE: 'wayland', WAYLAND_DISPLAY: 'wayland-0' } });
  assert.deepEqual(d.computer.session, { type: 'wayland', typing: false, followsApps: false });
  assert.equal(d.computer.keys, 'not allowed by this computer');
  assert.deepEqual(d.phones[0].codes.map(c => c.code), ['D1']);
  assert.equal(d.computer.driver, undefined, 'no Windows driver line on Linux');
  const { body } = problemReport(d);
  assert.match(body, /\nLinux session: Wayland; live typing: needs an X11 session; deck pages follow apps: needs an X11 session\n/);
  assert.match(body, /\nComputer input: ready; keys and mouse: not allowed by this computer; gamepads: not available\n/);
  assert.equal(sessionLine({ type: 'x11', typing: true, followsApps: true }), 'Linux session: X11; live typing: available; deck pages follow apps: yes');
  assert.equal(diagnosticSnapshot({ backend: { os: 'Linux', textInput: true }, platform: 'linux', env: { DISPLAY: ':0' } }).computer.session.type, 'x11');
  // X11 without a window manager that names the active window: the desktop, not the session, is why.
  assert.equal(sessionLine({ type: 'x11', typing: true, followsApps: false }), 'Linux session: X11; live typing: available; deck pages follow apps: no, this desktop does not say which window is active');
});
