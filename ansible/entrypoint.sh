#!/bin/sh
set -e
: "${SERVER_IP:?Set SERVER_IP to the EC2 public IP (terraform output ec2_public_ip)}"
# Windows-mounted files are world-readable, which ssh refuses - use a private copy of the key.
cp /key.pem /tmp/key.pem
chmod 600 /tmp/key.pem
cd /project/ansible
export ANSIBLE_CONFIG=/project/ansible/ansible.cfg
exec ansible-playbook -i "${SERVER_IP}," -u ubuntu --private-key /tmp/key.pem site.yml "$@"
