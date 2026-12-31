import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs/promises';
import os from 'node:os';
import path from 'node:path';
import {setUpLinux, askForLinuxSetup} from '../runtime/linux-setup.mjs';

const folder = async t => { const d = await fs.mkdtemp(path.join(os.tmpdir(), 'controller-linux-setup-')); t.after(() => fs.rm(d, {recursive: true, force: true})); return d; };
test('the setup gives this one device to the person at the computer, now and after a restart', async t => {
  const root = await folder(t), ran = [];
  assert.equal(await setUpLinux({root, runCommand: async (...a) => { ran.push(a); return a[0] === 'modprobe' ? 1 : 0; }}), 0, 'a kernel with uinput built in is fine');
  const rule = await fs.readFile(path.join(root, 'etc/udev/rules.d/70-controller-plus.rules'), 'utf8');
  assert.equal(rule, 'KERNEL=="uinput", SUBSYSTEM=="misc", TAG+="uaccess", OPTIONS+="static_node=uinput"\n'); assert(!/MODE|GROUP|0666/.test(rule), 'never open to everybody');
  assert.equal(await fs.readFile(path.join(root, 'etc/modules-load.d/controller-plus.conf'), 'utf8'), 'uinput\n');
  assert.deepEqual(ran.map(a => [a[0], a[1][0]].join(' ')), ['modprobe uinput', 'udevadm control', 'udevadm trigger', 'udevadm settle']);
  assert.equal(await setUpLinux({root, runCommand: async () => 1}), 1);
});
test('nobody with access is asked, with Steam on the computer for example', async t => {
  assert.equal(await askForLinuxSetup({directory: await folder(t), access: async () => true, runCommand: () => assert.fail('asked')}), 'ready');
});
test('one question of the system for the program itself, then the gamepad works without signing out', async t => {
  const directory = await folder(t), ran = []; let there = false, tries = 0;
  assert.equal(await askForLinuxSetup({directory, program: '/home/a b/controller-plus', wait: async () => {}, access: async () => there && ++tries > 2, runCommand: async (...a) => { ran.push(a); there = true; return 0; }}), 'ready');
  assert.deepEqual(ran, [['pkexec', ['/home/a b/controller-plus', '--setup']]]); assert.deepEqual(await fs.readdir(directory), []);
});
test('a no is remembered, and a computer without that question keeps the way by hand', async t => {
  const directory = path.join(await folder(t), 'new'); let asked = 0; const no = code => ({directory, wait: async () => {}, access: async () => false, runCommand: async () => { asked++; return code; }});
  assert.equal(await askForLinuxSetup(no(127)), 'unavailable'); assert.equal(await askForLinuxSetup(no(126)), 'declined'); assert.equal(await askForLinuxSetup(no(0)), 'declined'); assert.equal(asked, 2);
  assert.equal(await askForLinuxSetup({...no(0), directory: await folder(t)}), 'failed', 'the rule is there, but this system does not hand the device over');
});
