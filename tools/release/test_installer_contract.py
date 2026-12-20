"""Static installer safety contract. Actual installation is tested by verify-installer.ps1."""

from pathlib import Path
import re
import unittest

ROOT = Path(__file__).resolve().parents[2]
SCRIPT = ROOT / "tools/release/motionforge-installer.iss"
PRESERVED = {"Data", "Projects", "Skins", "Packs", "Particles", "Schematics"}
EXTENSIONS = {"miproject", "mproj", "miobject", "mani", "mimodel", "bbmodel", "obj", "glb", "prisma", "proj", "pobject", "pclip"}
# Obsolete package formats must never be registered as Windows file associations.
NATIVE_ONLY_EXTENSIONS = {"mfplugin", "mfsettings", "mfrequest"}


def fields(line):
    """Split Inno entries while preserving doubled quote escapes in values."""
    parts, current, quoted, index = [], [], False, 0
    while index < len(line):
        char = line[index]
        if char == '"':
            if quoted and index + 1 < len(line) and line[index + 1] == '"':
                current.append('"')
                index += 2
                continue
            quoted = not quoted
        elif char == ";" and not quoted:
            parts.append("".join(current).strip())
            current = []
        else:
            current.append(char)
        index += 1
    if quoted:
        raise ValueError("Unclosed Inno quoted value")
    parts.append("".join(current).strip())
    return dict(part.split(":", 1) for part in parts if part)


def sections():
    result, section = {}, ""
    for raw in SCRIPT.read_text(encoding="utf-8").splitlines():
        line = raw.strip()
        if not line or line.startswith((";", "#")):
            continue
        if line.startswith("[") and line.endswith("]"):
            section = line[1:-1]
            result[section] = []
        elif section:
            result[section].append(line)
    return result


class InstallerContract(unittest.TestCase):
    def setUp(self):
        self.sections = sections()

    def test_per_user_in_place_and_no_recursive_uninstall_deletion(self):
        setup = dict(line.split("=", 1) for line in self.sections["Setup"])
        self.assertEqual(setup["PrivilegesRequired"], "lowest")
        self.assertEqual(setup["DefaultDirName"], r"{localappdata}\Programs\MotionForge")
        self.assertEqual(setup["UsePreviousAppDir"], "yes")
        self.assertEqual(setup["AppId"], "{code:GetInstallId}")
        self.assertNotIn("UninstallDelete", self.sections)
        self.assertEqual(self.sections["InstallDelete"], [r'Type: files; Name: "{app}\MotionForgePluginHost.exe"'])
        code = "\n".join(self.sections["Code"])
        self.assertIn("PrepareToInstall", code)
        self.assertIn("not ValidDestination(WizardDirValue)", code)
        self.assertIn("IsMotionForgeInstall", code)
        self.assertEqual(setup["AppVerName"], "MotionForge")
        self.assertNotRegex(code, r"(?i)DelTree|DeleteFile|RemoveDir")

    def test_setup_and_uninstall_artwork_share_brand_and_preserve_gate(self):
        setup = dict(line.split("=", 1) for line in self.sections["Setup"])
        self.assertEqual(setup["WizardStyle"], "modern")
        self.assertIn("WizardStyle=modern dynamic windows11 excludelightbuttons", self.sections["Setup"])
        self.assertTrue(setup["WizardImageFile"].endswith("wizard-panel.bmp"))
        self.assertTrue(setup["WizardSmallImageFile"].endswith("wizard-brand.bmp"))
        code = "\n".join(self.sections["Code"])
        self.assertIn("procedure InitializeUninstallProgressForm", code)
        self.assertIn("procedure CurPageChanged", code)
        build = (ROOT / "tools/release/build-installer.ps1").read_text(encoding="utf-8")
        self.assertLess(build.index("New-WizardArtwork -Path"), build.index("function Build-Setup"))
        self.assertIn("System.Drawing.Imaging.ImageFormat]::Bmp", build)
        self.assertIn("verify-installer.ps1", build)

    def test_dynamic_appid_is_valid_at_compiler_startup(self):
        setup = dict(line.split("=", 1) for line in self.sections["Setup"])
        self.assertEqual(setup["AppId"], "{code:GetInstallId}")
        # Inno Setup rejects the default yes when AppId includes constants.
        self.assertEqual(setup["UsePreviousLanguage"], "no")
        self.assertEqual(setup["UsePreviousPrivileges"], "no")
        self.assertEqual(setup["UsePreviousAppDir"], "yes")
        self.assertEqual(setup["PrivilegesRequired"], "lowest")

    def test_fixture_preflight_precedes_expensive_build(self):
        workflow = (ROOT / ".github/workflows/motionforge-windows-release.yml").read_text(encoding="utf-8")
        preflight = workflow.index("build-installer.ps1 -FixtureOnly")
        self.assertLess(preflight, workflow.index("Build the current GML translator"))
        self.assertLess(preflight, workflow.index("Build official static Qt"))
        self.assertIn("python tools/release/test_installer_contract.py", workflow)
        self.assertIn("Build and verify Windows Setup and uninstall", workflow)

    def test_mutable_folders_have_preservation_flags(self):
        files = [{k.strip(): v.strip() for k, v in fields(line).items()} for line in self.sections["Files"]]
        general = next(item for item in files if item["Source"] == r"{#PackageDir}\*")
        for folder in PRESERVED:
            entry = next(item for item in files if item["DestDir"] == "{app}\\" + folder)
            self.assertIn("uninsneveruninstall", entry["Flags"].split())
            self.assertIn("onlyifdoesntexist", entry["Flags"].split())
            self.assertIn("\\" + folder, general["Excludes"].split(","))
            self.assertIn("\\" + folder + "\\*", general["Excludes"].split(","))

    def test_optional_openwith_only_and_version_owned_keys(self):
        tasks = [{k.strip(): v.strip() for k, v in fields(line).items()} for line in self.sections["Tasks"]]
        for task in tasks:
            self.assertIn("unchecked", task["Flags"].split())
        registry = [{k.strip(): v.strip() for k, v in fields(line).items()} for line in self.sections["Registry"]]
        extensions = set()
        for entry in registry:
            self.assertEqual(entry["Root"], "HKCU")
            self.assertIn("Tasks", entry)
            self.assertNotIn("UserChoice", entry["Subkey"])
            if entry["Subkey"].startswith("Software\\Classes\\."):
                match = re.fullmatch(r"Software\\Classes\\\.([a-z]+)\\OpenWithProgids", entry["Subkey"])
                self.assertIsNotNone(match, "Do not write extension defaults")
                extensions.add(match[1])
                self.assertEqual(entry["ValueName"], "{#FileProgId}")
                self.assertIn("uninsdeletevalue", entry["Flags"].split())
        self.assertEqual(extensions, EXTENSIONS)
        command = next(entry for entry in registry if entry["Subkey"].endswith("\\shell\\open\\command"))
        self.assertEqual(command["ValueData"], '"{app}\\MotionForge.exe" --open "%1"')

    def test_shell_formats_match_native_parser(self):
        parser = (ROOT / "CppProject/Launch/OpenRequest.hpp").read_text(encoding="utf-8")
        block = re.search(r"supported = \{(.*?)\};", parser, re.S)[1]
        self.assertEqual(set(re.findall(r'"([a-z]+)"', block)), EXTENSIONS)
        self.assertTrue(EXTENSIONS.isdisjoint(NATIVE_ONLY_EXTENSIONS))
        smoke = (ROOT / "tools/release/verify-installer.ps1").read_text(encoding="utf-8")
        for extension in NATIVE_ONLY_EXTENSIONS:
            self.assertIn("'." + extension + "'", smoke)

    def test_guard_dialogs_cannot_block_silent_setup(self):
        code = "\n".join(self.sections["Code"])
        self.assertNotRegex(code, r"\bMsgBox\s*\(")
        self.assertIn("SuppressibleMsgBox", code)
        smoke = (ROOT / "tools/release/verify-installer.ps1").read_text(encoding="utf-8")
        setup_calls = re.findall(r"Invoke-Program \$Installer @\((.*?)\)", smoke)
        self.assertEqual(len(setup_calls), 3)
        for call in setup_calls:
            self.assertIn("'/SP-'", call)
            self.assertIn("'/SUPPRESSMSGBOXES'", call)

    def test_fixture_only_runs_shared_smoke_before_full_payload_requirements(self):
        build = (ROOT / "tools/release/build-installer.ps1").read_text(encoding="utf-8")
        self.assertIn("[switch] $FixtureOnly", build)
        gate = re.search(r"if \(\$FixtureOnly\) \{.*?^\}", build, re.M | re.S)
        self.assertIsNotNone(gate)
        self.assertRegex(gate[0], r"\breturn\b")
        before, after = build[:gate.start()], build[gate.end():]
        self.assertIn("& cl.exe @compilerArguments", before)
        self.assertIn("$fixtureSetup = Build-Setup $fixture", before)
        self.assertIn("-Installer $fixtureSetup -Payload $fixture -Version $fixtureVersion", before)
        for required in ("'VERSION'", "'installation-manifest.json'", "'build-info.json'", "'verify-windows-package.py'", "'SHA256SUMS.txt'"):
            self.assertNotIn(required, before)
            self.assertIn(required, after)
        self.assertIn("$installer = Build-Setup $package $dist $version $numeric", after)

    def test_compiler_version_uses_running_engine_not_exe_metadata(self):
        build = (ROOT / "tools/release/build-installer.ps1").read_text(encoding="utf-8")
        self.assertNotRegex(build, r"GetVersionInfo\(\$CompilerPath\)")
        self.assertIn("$compilerOutput = @(& $CompilerPath $compilerProbe 2>&1)", build)
        self.assertIn("Output=no", build)
        self.assertIn("Compiler engine version:", build)
        self.assertIn("if (-not $engineMatch.Success)", build)
        self.assertIn("[version]$compilerVersion -lt [version]'6.3.0'", build)
        self.assertIn("inno_setup_version = $compilerVersion", build)


if __name__ == "__main__":
    unittest.main()


