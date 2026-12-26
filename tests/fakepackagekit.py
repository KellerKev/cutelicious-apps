#!/usr/bin/env python3
"""A pretend PackageKit for tests, on a private bus. It installs nothing.

The name of the first package decides what happens: good, removal, denied, broken or slow.
The order of the signals is the one of PackageKit 1.3 with apt.
"""
from gi.repository import Gio, GLib

NAME = "org.freedesktop.PackageKit"
MAIN = Gio.DBusNodeInfo.new_for_xml(f"""<node><interface name="{NAME}">
<method name="CreateTransaction"><arg direction="out" type="o"/></method>
<property name="VersionMajor" type="u" access="read"/>
</interface></node>""").interfaces[0]
WORK = Gio.DBusNodeInfo.new_for_xml(f"""<node><interface name="{NAME}.Transaction">
<method name="SetHints"><arg direction="in" type="as"/></method>
<method name="Cancel"/>
<method name="Resolve"><arg direction="in" type="t"/><arg direction="in" type="as"/></method>
<method name="UpdatePackages"><arg direction="in" type="t"/><arg direction="in" type="as"/></method>
<method name="InstallPackages"><arg direction="in" type="t"/><arg direction="in" type="as"/></method>
<method name="RemovePackages"><arg direction="in" type="t"/><arg direction="in" type="as"/><arg direction="in" type="b"/><arg direction="in" type="b"/></method>
<property name="Role" type="u" access="read"/>
</interface></node>""").interfaces[0]
SIMULATE, ONLY_TRUSTED = 1 << 2, 1 << 1
UPDATE_ROLE = 22
SUCCESS, FAILED, CANCELLED = 1, 2, 3
bus = Gio.bus_get_sync(Gio.BusType.SESSION)
count = 0


class Transaction:
    def __init__(self, path):
        self.path, self.hints, self.waiting = path, [], False
        bus.register_object(path, WORK, self.call, lambda *a: GLib.Variant("u", UPDATE_ROLE), None)

    def emit(self, signal, kind, *values):
        bus.emit_signal(None, self.path, NAME + ".Transaction", signal, GLib.Variant(kind, values))

    def set(self, **values):
        kinds = {"AllowCancel": "b"}
        changed = {k: GLib.Variant(kinds.get(k, "u"), v) for k, v in values.items()}
        bus.emit_signal(None, self.path, "org.freedesktop.DBus.Properties", "PropertiesChanged",
                        GLib.Variant("(sa{sv}as)", (NAME + ".Transaction", changed, [])))

    def package(self, info, package_id):
        self.emit("Package", "(uss)", info, package_id, "")

    def end(self, code, error=None):
        if error:
            self.emit("ErrorCode", "(us)", *error)
        self.set(Status=18)
        self.emit("Finished", "(uu)", code, 1)

    def call(self, _bus, _sender, _path, _interface, method, args, invocation):
        invocation.return_value(None)
        if method == "SetHints":
            self.hints = args.unpack()[0]
        elif method == "Cancel" and self.waiting:
            self.end(CANCELLED, (17, "cancelled"))
        elif method == "Resolve":
            for name in args.unpack()[1]:
                if name != "missing":
                    self.package(2, name + ";1;amd64;test")
            self.end(SUCCESS)
        elif method == "RemovePackages":
            flags, ids, allow_deps, autoremove = args.unpack()
            if not allow_deps or autoremove:
                self.end(FAILED, (4, "wrong arguments"))
                return
            if flags & SIMULATE:
                self.package(13, ids[0])
                self.package(13, "depends-on-it;1;amd64;installed")
            self.end(SUCCESS)
        elif method in ("UpdatePackages", "InstallPackages"):
            steps = self.update(*args.unpack())
            GLib.timeout_add(20, lambda: next(steps, "done") != "done")

    def update(self, flags, ids):  # pauses at each yield
        name = ids[0].split(";")[0]
        self.set(Status=2)
        self.set(AllowCancel=True)
        yield
        self.set(Status=27)      # loading the cache runs to 100 by itself
        self.set(Percentage=100)
        if not flags & ONLY_TRUSTED or "interactive=true" not in self.hints:
            self.end(FAILED, (4, "wrong flags or hints"))
            return
        if flags & SIMULATE:
            if name == "removal":
                self.package(13, "zebra;1;amd64;installed")
                self.package(13, "ant;1;amd64;installed")
            self.package(11, ids[0])
            self.end(SUCCESS)
            return
        if name == "denied":
            self.set(Status=31)
            self.end(FAILED, (48, "Failed to obtain authentication."))
            return
        self.set(Status=8)
        yield
        self.set(Percentage=30)
        self.package(10, ids[0])
        yield
        if name == "slow":
            self.waiting = True
            return
        self.set(AllowCancel=False)
        self.set(Percentage=101)
        yield
        self.set(Status=10)
        yield
        self.package(11, ids[0])
        self.set(Percentage=60)
        yield
        if name == "broken":
            self.end(FAILED, (16, "dpkg said no"))
            return
        if len(ids) > 1:
            self.emit("RequireRestart", "(us)", 4, "apt-backend;;;")
        self.end(SUCCESS)


def create(_bus, _sender, _path, _interface, _method, _args, invocation):
    global count
    count += 1
    path = f"/{count}_test"
    Transaction(path)
    invocation.return_value(GLib.Variant("(o)", (path,)))


bus.register_object("/org/freedesktop/PackageKit", MAIN, create, lambda *a: GLib.Variant("u", 1), None)
Gio.bus_own_name_on_connection(bus, NAME, 0, lambda *a: print("ready", flush=True), None)
GLib.MainLoop().run()
