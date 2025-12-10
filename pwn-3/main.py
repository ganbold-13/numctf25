import asyncio
import base64 # <-- Import base64
import binascii # <-- To catch decoding errors
from fastapi import FastAPI, HTTPException
from fastapi.responses import JSONResponse
from pydantic import BaseModel
# Import CORS middleware to allow the frontend to call the API
from fastapi.middleware.cors import CORSMiddleware

# Initialize the FastAPI application
app = FastAPI()

# --- CORS Configuration ---
# This allows your HTML/JS frontend (running on a different "origin")
# to make requests to your Python backend.
origins = [
    "http://localhost",
    "http://127.0.0.1",
    "http://127.0.0.1:5500", # Common for VS Code Live Server
    "http://0.0.0.0", # Docker support
    "http://0.0.0.0:8000", # Docker port
    "null" # Allows opening the HTML file directly
]

app.add_middleware(
    CORSMiddleware,
    allow_origins=origins,
    allow_credentials=True,
    allow_methods=["*"],
    allow_headers=["*"],
)

# --- Updated Pydantic Model ---
# Expects a base64 encoded string
class CommandInput(BaseModel):
    input_data_b64: str

async def execute_local_binary(command: str, input_data) -> tuple[str, str, int]:
    """Asynchronously executes a command, optionally piping input to stdin."""
    process = await asyncio.create_subprocess_shell(
        'setarch $(uname -m) -R ' + command,
        stdin=asyncio.subprocess.PIPE if input_data else None,
        stdout=asyncio.subprocess.PIPE,
        stderr=asyncio.subprocess.PIPE
    )
    input_bytes = input_data if input_data else None
    stdout, stderr = await process.communicate(input=input_bytes)
    return (
        stdout,
        stderr,
        process.returncode
    )

# --- Updated API Route for Binary 4 ---
@app.post("/write")
async def run_write(payload: CommandInput):
    """
    Executes a binary, decoding base64 input from the request body
    and sending it to the binary's stdin.
    """
    print(f"Received base64 payload: {payload.input_data_b64}")

    try:
        # Decode the base64 string into raw bytes
        decoded_input = base64.b64decode(payload.input_data_b64)
    except (binascii.Error, UnicodeDecodeError) as e:
        # Handle cases where the input is not valid base64 or not valid UTF-8
        raise HTTPException(
            status_code=400, # Bad Request
            detail=f"Invalid base64 or UTF-8 data provided. Error: {e}"
        )
    # Write bytes to data file (synchronous IO is fine inside async route)
    try:
        with open('./bin/data.txt', 'wb') as f:
            f.write(decoded_input)
    except OSError as e:
        raise HTTPException(status_code=500, detail=f"Write failed: {e}")

    return JSONResponse(content={"output": "success"})

@app.get("/read")
async def run_read():
    try:
        with open('./bin/data.txt', 'rb') as f:
            file_bytes = f.read()
    except FileNotFoundError:
        return JSONResponse(content={"output": ""})
    except OSError as e:
        raise HTTPException(status_code=500, detail=f"Read failed: {e}")

    # Decode as UTF-8 for frontend display; replace invalid bytes
    text_output = file_bytes.decode('utf-8', errors='replace')
    return JSONResponse(content={"output": text_output})

@app.get("/format")
async def run_format():

    stdout, stderr, returncode = await execute_local_binary(
        "./bin/chall",
        input_data=b'format You\'ve reached your limit on GPT-6'
    )

    if returncode != 0:
        raise HTTPException(
            status_code=500,
            detail=f"backend failed with error: {stderr}"
        )

    return JSONResponse(content={"output": base64.b64encode(stdout).decode('utf-8')})