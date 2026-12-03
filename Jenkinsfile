pipeline {
    agent any

    environment {
        IMAGE_NAME = "localhost:5001/traffic-api"
    }

    stages {
        stage('Checkout') {
            steps {
                echo 'جاري سحب الكود من GitHub...'
                checkout scm
            }
        }

        stage('Build Docker Image') {
            steps {
                echo 'جاري بناء صورة الـ API...'
                sh 'docker build -t $IMAGE_NAME:latest ./api'
            }
        }

        stage('Push to Local Registry') {
            steps {
                echo 'جاري رفع الصورة للـ registry المحلي...'
                sh 'docker push $IMAGE_NAME:latest'
            }
        }

        stage('Done') {
            steps {
                echo 'تم بناء ورفع الصورة الجديدة بنجاح!'
            }
        }
    }

    post {
        success {
            echo '✅ الـ Pipeline نجح بالكامل'
        }
        failure {
            echo '❌ الـ Pipeline فشل، راجع الـ logs فوق'
        }
    }
}
