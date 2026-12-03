output "ec2_public_ip" {
  description = "الـ IP العام للسيرفر"
  value       = aws_instance.traffic_server.public_ip
}

output "ssh_connection_command" {
  description = "أمر الاتصال بالسيرفر عبر SSH"
  value       = "ssh -i ${var.key_name}.pem ubuntu@${aws_instance.traffic_server.public_ip}"
}

output "s3_bucket_name" {
  description = "اسم الـ S3 bucket اللي اتعمل"
  value       = aws_s3_bucket.traffic_backups.bucket
}

output "grafana_url" {
  description = "Grafana dashboard (available after the Ansible playbook ran)"
  value       = "http://${aws_instance.traffic_server.public_ip}:3000"
}

output "esp32_server_url" {
  description = "Put this in SERVER_URL in the ESP32 firmware"
  value       = "http://${aws_instance.traffic_server.public_ip}:5000/api/traffic-data"
}
