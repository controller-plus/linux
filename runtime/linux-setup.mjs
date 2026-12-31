// A program can only create a gamepad on Linux with access to /dev/uinput. Steam's device rules give it to whoever sits
// at the computer. Without Steam nobody has it, and it used to take five commands in a terminal. Now the system asks once
// for the password (pkexec), and "controller-plus --setup" puts the same rule there, limited to this one device.
import { constants } from 'node:fs';
import fs from 'node:fs/promises';
import path from 'node:path';
import { spawn } from 'node:child_process';

export const DEVICE = '/dev/uinput';
const FILES = {
  // Load the module at every start of the computer.
  '/etc/modules-load.d/controller-plus.conf': 'uinput\n',
  // "uaccess" gives the device to the person who is signed in at this computer, and takes it back afterwards.
  '/etc/udev/rules.d/70-controller-plus.rules': 'KERNEL=="uinput", SUBSYSTEM=="misc", TAG+="uaccess", OPTIONS+="static_node=uinput"\n',
};
const run = (file, args, spawnProcess = spawn) => new Promise(resolve => {
  const child = spawnProcess(file, args, { stdio: 'ignore' });
  child.once('error', () => resolve(127)); child.once('exit', code => resolve(code ?? 1));
});
const pause = ms => new Promise(resolve => setTimeout(resolve, ms));

export const hasAccess = (device = DEVICE) => fs.access(device, constants.W_OK).then(() => true, () => false);

/** The setup itself, run by the system as its administrator. Returns an exit code. */
export async function setUpLinux({ root = '/', runCommand = run } = {}) {
  for (const [file, text] of Object.entries(FILES)) {
    const target = path.join(root, file);
    await fs.mkdir(path.dirname(target), { recursive: true });
    await fs.writeFile(target, text, { mode: 0o644 });
  }
  // The module can be built into the kernel, then modprobe has nothing to do.
  await runCommand('modprobe', ['uinput']);
  if (await runCommand('udevadm', ['control', '--reload-rules'])) return 1;
  if (await runCommand('udevadm', ['trigger', '--name-match=uinput'])) return 1;
  await runCommand('udevadm', ['settle', '--timeout=5']);
  return 0;
}

/**
 * Asks once per user, and only when there is no access: a no is remembered in the state folder, and the desktop page
 * still explains the way by hand. Returns ready, declined, unavailable or failed.
 */
export async function askForLinuxSetup({ directory, program = process.execPath, device = DEVICE, runCommand = run, access = hasAccess, wait = pause } = {}) {
  if (await access(device)) return 'ready';
  const asked = path.join(directory, 'uinput-asked');
  if (await fs.stat(asked).catch(() => null)) return 'declined';
  const code = await runCommand('pkexec', [program, '--setup']);
  if (code === 127) return 'unavailable'; // no pkexec, or nobody there who could show the question
  await fs.mkdir(directory, { recursive: true, mode: 0o700 });
  await fs.writeFile(asked, '', { mode: 0o600 });
  if (code) return code === 126 ? 'declined' : 'failed';
  // The system hands the device over a moment after the rule is there.
  for (let i = 0; i < 20; i++) { if (await access(device)) { await fs.rm(asked, { force: true }); return 'ready'; } await wait(150); }
  return 'failed';
}
