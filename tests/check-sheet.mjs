// Run the actual decision and text export functions with synthetic observations.
import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import { runInNewContext } from "node:vm";
import test from "node:test";

const page = readFileSync(new URL("../webapp/index.html", import.meta.url), "utf8");
const js = page.match(/<script>([\s\S]*?)<\/script>/)[1];
const elements = new Map(Array.from(page.matchAll(/\bid="([^"]+)"/g), ([, id]) => [id, {
    value: "", dataset: {}, addEventListener() {}, setAttribute() {},
    get selectedOptions() { return [{textContent: this.value}]; }
}]));
const get = id => elements.get(id);
const app = {document: {getElementById: get}};
runInNewContext(js, app);

test("only the correct model gets an InS result", () => {
    assert.equal(app.assess("eq", "ins", "short", "")[0], "ready");
    for (const other of ["", "ble", "other"])
        assert.notEqual(app.assess(other, "ins", "short", "")[0], "ready");
    for (const screen of ["f1", "f2", "f3", "ada", "other"])
        assert.equal(app.assess("eq", screen, "unknown", "1.48")[0], "stop");
    for (const screen of ["moving", "time", "off", ""])
        assert.equal(app.assess("eq", screen, "unknown", "")[0], "wait");
    assert.equal(app.assess("eq", "normal", "unknown", "")[0], "ready");
});

test("abnormal motor run takes priority, including when version is invalid", () => {
    for (const screen of ["ins", "normal", "time", "moving"])
        assert.equal(app.assess("eq", screen, "trouble", "oops")[0], "stop");
});

test("export has an optional version and cannot retain hidden observations", () => {
    assert.equal(app.update(), "");
    get("model").value = "eq";
    get("screen").value = "ins";
    get("version").value = "1,48";
    assert.match(app.update(), /1\.48/);
    assert.equal(get("save").disabled, false);
    for (const value of ["0000", "12ab", "<br>", "000000", "1.234"]) {
        get("version").value = value;
        assert.equal(app.update(), "");
        assert.equal(get("save").disabled, true);
    }
    get("version").value = "";
    assert.match(app.update(), /unbekannt/);
    get("version").value = "2.02";
    get("model").value = "other";
    assert.doesNotMatch(app.update(), /2\.02|InS/);
    assert.equal(get("fields").hidden, true);
});

test("the sheet stays local", () => {
    assert.match(page, /connect-src 'none'/);
    assert.doesNotMatch(page, /\b(?:src|href|action)\s*=\s*["']https?:/);
    assert.doesNotMatch(js, /navigator|localStorage|fetch\(|WebSocket|XMLHttpRequest/);
});
