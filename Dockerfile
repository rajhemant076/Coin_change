# ── Build stage: compile the C binary ────────────────────────────────────────
FROM gcc:13-bookworm AS builder
WORKDIR /build
COPY coinchange.c .
RUN gcc -O2 -o coinchange coinchange.c -lm

# ── Runtime stage: Python + Flask ────────────────────────────────────────────
FROM python:3.11-slim
WORKDIR /app

# Copy pre-compiled binary from builder and make it executable
COPY --from=builder /build/coinchange ./coinchange
RUN chmod +x ./coinchange

# Install Python dependencies
COPY requirements.txt .
RUN pip install --no-cache-dir -r requirements.txt

# Copy frontend and server files
COPY app.py index.html style.css script.js ./

EXPOSE 5000
ENV PORT=5000

CMD ["python", "app.py"]
