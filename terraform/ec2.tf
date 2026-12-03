# نجيب أحدث نسخة Ubuntu 22.04 تلقائيًا (بدل ما نكتب AMI ID ثابت ممكن يتغير)
data "aws_ami" "ubuntu" {
  most_recent = true
  owners      = ["099720109477"] # Canonical

  filter {
    name   = "name"
    values = ["ubuntu/images/hvm-ssd/ubuntu-jammy-22.04-amd64-server-*"]
  }
}

resource "aws_instance" "traffic_server" {
  ami                    = data.aws_ami.ubuntu.id
  instance_type          = var.instance_type
  key_name               = var.key_name
  vpc_security_group_ids = [aws_security_group.traffic_project_sg.id]

  # First-boot script: only the basics. Ansible does the real configuration afterwards.
  user_data = <<-EOF
              #!/bin/bash
              apt-get update -y
              apt-get install -y docker.io git
              systemctl enable docker
              systemctl start docker
              EOF

  tags = {
    Name = "traffic-management-server"
  }
}
