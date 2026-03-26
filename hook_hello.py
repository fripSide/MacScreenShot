import json
import signal
import sys
from pathlib import Path

import frida


ROOT = Path(__file__).resolve().parent
HELLO_PATH = ROOT / "hello"
LIBSC_PATH = ROOT / "libsc.dylib"

AGENT_SOURCE = """
'use strict';

const libscPath = %s;
const libscName = %s;

function log(type, payload) {
    send({ type, payload });
}

function hookHello() {
    const mainModule = Process.mainModule;
    const fAddress =
        mainModule.findExportByName('f') ||
        mainModule.findExportByName('_f');

    if (fAddress === null) {
        log('warn', 'Could not find function f in hello');
        return;
    }

    log('hook', 'Hooked hello!f at ' + fAddress);

    Interceptor.attach(fAddress, {
        onEnter(args) {
            log('f', 'f(' + args[0].toInt32() + ')');
        }
    });
}

function callScreenshot() {
    const libsc = Module.load(libscPath);
    libsc.ensureInitialized();

    const screenshotAddress =
        libsc.findExportByName('screenshot') ||
        libsc.findExportByName('_screenshot');

    if (screenshotAddress === null) {
        throw new Error('Could not find screenshot export in ' + libscName);
    }

    log('call', 'Calling ' + libscName + '!screenshot at ' + screenshotAddress);
    new NativeFunction(screenshotAddress, 'void', [])();
    log('call', 'screenshot() finished');
}

setImmediate(function () {
    hookHello();
    callScreenshot();
});
"""


def on_message(message, _data):
    if message["type"] == "send":
        payload = message["payload"]
        if isinstance(payload, dict):
            print(f"[{payload['type']}] {payload['payload']}")
        else:
            print(payload)
        return

    if message["type"] == "error":
        print(message["stack"], file=sys.stderr)
        return

    print(message)


def main():
    if not HELLO_PATH.exists():
        raise FileNotFoundError(f"Missing target binary: {HELLO_PATH}")

    if not LIBSC_PATH.exists():
        raise FileNotFoundError(
            f"Missing library: {LIBSC_PATH}. Run `sh build.sh` first."
        )

    device = frida.get_local_device()
    pid = device.spawn([str(HELLO_PATH)])
    print(f"Spawned hello with pid {pid}")

    session = device.attach(pid)
    script = session.create_script(
        AGENT_SOURCE % (json.dumps(str(LIBSC_PATH)), json.dumps(LIBSC_PATH.name))
    )
    script.on("message", on_message)
    script.load()

    device.resume(pid)
    print("hello resumed. Press Ctrl+C to stop.")

    def cleanup(_signum=None, _frame=None):
        try:
            session.detach()
        except frida.Error:
            pass

        try:
            device.kill(pid)
        except frida.Error:
            pass
        finally:
            sys.exit(0)

    signal.signal(signal.SIGINT, cleanup)
    signal.signal(signal.SIGTERM, cleanup)
    signal.pause()


if __name__ == "__main__":
    main()
