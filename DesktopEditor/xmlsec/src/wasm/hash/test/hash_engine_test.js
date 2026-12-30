#!/usr/bin/env node
// SPDX-FileCopyrightText: 2026 Euro-Office contributors
// SPDX-License-Identifier: AGPL-3.0-only
//
// Checks the built hash engine, which the editors use to protect documents,
// sheets and workbooks with a password. It runs in a worker there: no window.
//
// Usage: node hash_engine_test.js <dir with engine.js and engine.wasm>

"use strict";

const assert = require("node:assert/strict");
const crypto = require("node:crypto");
const fs = require("node:fs");
const path = require("node:path");
const vm = require("node:vm");

const dir = process.argv[2];
const url = "https://example.org/hash/engine.js";

// The number of the algorithm in the engine, its name here
const algorithms = [[3, "ripemd160"], [4, "sha1"], [5, "sha256"], [6, "sha384"], [7, "sha512"]];

function expected(password, salt, spinCount, name)
{
	const hash = (...parts) => parts.reduce((h, part) => h.update(part), crypto.createHash(name)).digest();
	let value = hash(Buffer.from(salt, "base64"), Buffer.from(password, "utf16le"));
	for (let i = 0; i < spinCount; i++)
	{
		const step = Buffer.alloc(4);
		step.writeUInt32LE(i);
		value = hash(value, step);
	}
	return value.toString("base64");
}

function run(value)
{
	return new Promise((resolve, reject) => {
		setTimeout(() => reject(new Error("no answer in 60 s")), 60000).unref();
		const context = vm.createContext({
			console, setTimeout, clearTimeout, TextDecoder, TextEncoder, URL, WebAssembly, Response,
			location: {href: url}, navigator: {userAgent: "test"}, importScripts: () => {},
			postMessage: (message) => resolve(message.hashValue),
			fetch: async (file) => new Response(fs.readFileSync(path.join(dir, path.basename(String(file)))), {headers: {"Content-Type": "application/wasm"}})
		});
		vm.runInContext("self = globalThis; var WorkerGlobalScope = Object;", context);
		vm.runInContext(fs.readFileSync(path.join(dir, "engine.js"), "utf8"), context, {filename: "engine.js"});
		context.onmessage({data: {type: "hash", value}});
	});
}

(async () => {
	const salt = "yrGivlyCImiWnryRee1OJw==";
	const cases = algorithms.flatMap(([alg, name]) => [["secret", 0], ["b\u00e6k\u20ac", 1000]].map(([password, spinCount]) => ({password, salt, spinCount, alg, name})));
	const result = await run(cases.map(({password, salt, spinCount, alg}) => ({password, salt, spinCount, alg})));
	assert.deepEqual(Array.from(result), cases.map((c) => expected(c.password, c.salt, c.spinCount, c.name)));
	console.log(`hash engine: ${cases.length} hashes are right`);
	process.exit(0);
})().catch((error) => {
	console.error(error);
	process.exit(1);
});
