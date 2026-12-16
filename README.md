# Mini Distributed Key-Value Store

A distributed key-value store written in C++.

Clients talk to a cluster of independent node processes using a simple request/response protocol with `GET`, `SET` and `DELETE`.

## Build and test

```bash
scripts/build.sh            # builds into build/ and runs the tests
scripts/build.sh address    # same with a sanitizer: thread, address or undefined
```

The node binary is `build/src/node/node`.

## Running a node

```bash
./build/src/node/node --id 1 --port 7001
```

| Option | Env variable | Default | Description |
|---|---|---|---|
| `--id` | `KV_NODE_ID` | — | **Required.** Node ID |
| `-p, --port` | `KV_PORT` | `2137` | Listen port, `1`–`65535` |
| `--log-level` | `KV_LOG_LEVEL` | `info` | `debug`, `info`, `warn` or `error` |
| `--config` | — | `node.ini` | Config file to read |

A node ID is 1–4 digits, optionally followed by `-` and two letters: `7`, `1234`, `12-ab`.

## Config file

Keys are the long option names without `--`:

```ini
id = 1
port = 7001
log-level = debug
```

- Without `--config`, `node.ini` is read from the current directory if it exists.
- Unknown keys are an error.

## Priority

Command line > config file > environment variable > default.

The config file beating environment variables is intentional.
An invalid environment variable value is ignored and the next source is used.

## Exit codes

| Code | Meaning |
|---|---|
| `0` | Success, or `--help` |
| `64` | Invalid command line arguments |
| `78` | Invalid config: unreadable config file, unknown key or invalid node ID |
