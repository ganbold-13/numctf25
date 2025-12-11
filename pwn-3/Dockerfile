FROM ubuntu:22.04

# Set environment variables
ENV DEBIAN_FRONTEND=noninteractive
ENV PYTHONUNBUFFERED=1

# Install system dependencies
RUN apt-get update && apt-get install -y \
    python3 \
    python3-pip \
    python3-venv \
    gcc \
    make \
    nginx \
    curl \
    build-essential \
    && rm -rf /var/lib/apt/lists/*

# Set working directory
WORKDIR /app

# Copy requirements first for better caching
COPY requirements.txt .

# Install Python dependencies
RUN pip3 install --no-cache-dir -r requirements.txt

# Copy application files
COPY main.py .
COPY bin/chall ./bin/chall
COPY frontend/ ./frontend/

# Make the binary executable
RUN chmod +x ./bin/chall

# Create data.txt if it doesn't exist
RUN echo "The RACE began when the BABY CANARY sang — but only those who understood the OVERFLOW in its song could decipher the true FORMAT of the end." > ./bin/data.txt
RUN head -c 8 /dev/urandom > ./bin/canary.txt
RUN echo "NUMCTF{r4c3_c4n4ry_r0p_m4st3r_2025}" > /flag.txt
# RUN echo 0 > /proc/sys/kernel/randomize_va_space # Disable ASLR

# Configure nginx
COPY nginx.conf /etc/nginx/sites-available/default
RUN ln -sf /etc/nginx/sites-available/default /etc/nginx/sites-enabled/default

# Create startup script
COPY start.sh /start.sh
RUN chmod +x /start.sh

# Expose ports
EXPOSE 80 8000

# Set CORS origins for Docker
ENV CORS_ORIGINS="http://localhost,http://127.0.0.1,http://0.0.0.0"

# Start both services
CMD ["/start.sh"]
