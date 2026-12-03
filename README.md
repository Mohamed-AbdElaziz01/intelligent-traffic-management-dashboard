# Intelligent Traffic Management Dashboard

A smart traffic monitoring and control system that collects real-time data
from IR sensors connected to an ESP32, visualizes it live on Grafana, and is
fully automated end-to-end using modern DevOps tooling.

## Overview

- An **ESP32** reads 4 IR sensors (North, East, South, West) and counts passing vehicles
- It controls 4 traffic light signals (12 LEDs) with dynamic green-light timing based on congestion
- Data is sent to a **Flask API** over HTTP
- The API stores the data and exposes it as **Prometheus metrics**
- **Grafana** displays the data live on a pre-built dashboard
- The entire stack is containerized, orchestrated with **Kubernetes**, and automated with a **Jenkins CI/CD pipeline**

## Project Structure

```
traffic-project/
├── esp32-firmware/          # ESP32 (Arduino) firmware
├── api/                     # Flask API + Dockerfile
├── monitoring/               # Prometheus configuration
├── grafana/provisioning/     # Auto-provisioned data source + dashboard
├── nginx/                    # Reverse proxy configuration
├── k8s/                      # Kubernetes manifests (Deployments + Services)
├── jenkins/                  # Custom Jenkins image (with Docker CLI)
├── terraform/                # AWS infrastructure (EC2, security group, S3)
├── ansible/                  # Server configuration + deployment playbook
├── Jenkinsfile                # CI/CD pipeline definition
├── docker-compose.yml         # Local stack
├── docker-compose.cloud.yml   # Same stack for the EC2 server (deployed by Ansible)
└── README.md
```

## Running Locally (Docker Compose)

```bash
docker-compose up --build
```

| Service | URL |
|---|---|
| API | http://localhost:5000 |
| Nginx (reverse proxy) | http://localhost:8080 |
| Prometheus | http://localhost:9090 |
| Grafana | http://localhost:3001 (admin / admin) |
| Jenkins | http://localhost:8090 |

## Running on Kubernetes

```bash
docker build -t localhost:5001/traffic-api:latest ./api
docker push localhost:5001/traffic-api:latest
kubectl apply -f k8s/
kubectl get pods
```

## Testing Without Hardware

```bash
curl -X POST http://localhost:5000/api/traffic-data \
  -H "Content-Type: application/json" \
  -d '{"north": 5, "east": 2, "south": 8, "west": 1}'
```

## CI/CD Pipeline

The `Jenkinsfile` defines an automated pipeline that:
1. Checks out the latest code from GitHub
2. Builds a new Docker image for the API
3. Pushes the image to a local registry

Triggered manually or on every push (once a webhook/poll trigger is configured).

## ESP32 Wiring

Traffic-light modules (R/Y/G + GND) and IR sensors (OUT, VCC to 3V3, GND) - all GND on one shared rail.

| Direction | Board side | R | Y | G | IR OUT |
|---|---|---|---|---|---|
| North | left | 32 | 33 | 25 | 34 |
| West | left | 26 | 27 | 14 | 35 |
| East | right | 23 | 22 | 21 | 19 |
| South | right | 17 | 16 | 4 | 18 |

`esp32-firmware/traffic_module_test.ino` cycles every light and prints the sensor states - run it before the main firmware.

## Cloud Deployment (Terraform + Ansible)

**1. Provision the infrastructure (Terraform)**

Prerequisites: an AWS account, an access key configured (`aws configure` or `AWS_ACCESS_KEY_ID` / `AWS_SECRET_ACCESS_KEY` env vars), and a Key Pair created in the EC2 console (download the `.pem`).

```bash
cd terraform
cp terraform.tfvars.example terraform.tfvars   # edit key_name and s3_bucket_name
terraform init
terraform plan
terraform apply
```

Outputs: `ec2_public_ip`, `grafana_url`, `esp32_server_url`.

**2. Configure the server and deploy the stack (Ansible)**

No Ansible install needed - it runs in a container (PowerShell, from the project root):

```powershell
docker build -t traffic-ansible ./ansible
docker run --rm -e SERVER_IP=<ec2_public_ip> `
  -v "${PWD}:/project" `
  -v "C:\path\to\traffic-key.pem:/key.pem:ro" `
  traffic-ansible
```

The playbook installs Docker + Compose, copies the project to `/opt/traffic-project`, starts the stack and waits for the API and Grafana health checks.

**3. Use it**

- Grafana: `http://<ec2_public_ip>:3000` (admin / admin)
- Put `esp32_server_url` in `SERVER_URL` in the ESP32 firmware

**4. Clean up** (to avoid AWS charges): `terraform destroy`

## Tools Used

Docker · Kubernetes · Jenkins · Prometheus · Grafana · Nginx · Terraform · Ansible · Git

## Project Status

- [x] ESP32 firmware
- [x] Ingestion API (Dockerized)
- [x] Prometheus integration
- [x] Grafana dashboards (provisioned as code)
- [x] Nginx reverse proxy
- [x] Kubernetes manifests
- [x] CI/CD pipeline (Jenkins)
- [x] Terraform (AWS infrastructure)
- [x] Ansible (server configuration)
