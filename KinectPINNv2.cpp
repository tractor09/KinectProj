#include <Windows.h>
#include <iostream>
#include <NuiApi.h>
#include <opencv2/opencv.hpp>

void PrintHResult(const char* msg, HRESULT hr) {
    std::cout << msg << " HRESULT: 0x" << std::hex << hr << std::dec << std::endl;
}

int main()
{
    std::cout << "Kinect v1 - Force Initialize Test\n" << std::endl;

    int sensorCount = 0;
    HRESULT hr = NuiGetSensorCount(&sensorCount);
    std::cout << "Sensors found: " << sensorCount << std::endl;

    if (sensorCount == 0) {
        std::cout << "No sensors detected!" << std::endl;
        std::cin.get();
        return -1;
    }

    INuiSensor* pNuiSensor = nullptr;
    hr = NuiCreateSensorByIndex(0, &pNuiSensor);

    if (FAILED(hr) || pNuiSensor == nullptr) {
        std::cout << "Failed to create sensor!" << std::endl;
        std::cin.get();
        return -1;
    }

    HRESULT status = pNuiSensor->NuiStatus();
    std::cout << "Sensor status: 0x" << std::hex << status << std::dec << std::endl;

    std::cout << "\n*** WARNING: Power adapter may not be detected properly ***" << std::endl;
    std::cout << "This is common with third-party adapters." << std::endl;
    std::cout << "Attempting to initialize anyway...\n" << std::endl;

    // Try to initialize DESPITE the power warning
    hr = pNuiSensor->NuiInitialize(NUI_INITIALIZE_FLAG_USES_COLOR);
    PrintHResult("NuiInitialize", hr);

    if (FAILED(hr)) {
        std::cout << "\nInitialization failed!" << std::endl;

        if (hr == E_NUI_DEVICE_NOT_READY) {
            std::cout << "Device not ready - power adapter definitely not working." << std::endl;
        }
        else if (hr == E_NUI_ALREADY_INITIALIZED) {
            std::cout << "Already initialized - this is OK!" << std::endl;
            hr = S_OK;
        }

        if (FAILED(hr)) {
            std::cout << "\nYour third-party power adapter is likely incompatible." << std::endl;
            std::cout << "Recommendation: Get an official Microsoft Kinect power adapter." << std::endl;
            pNuiSensor->Release();
            std::cin.get();
            return -1;
        }
    }

    std::cout << "Initialization succeeded! Trying to open stream..." << std::endl;

    HANDLE colorStream = nullptr;
    hr = pNuiSensor->NuiImageStreamOpen(
        NUI_IMAGE_TYPE_COLOR,
        NUI_IMAGE_RESOLUTION_640x480,
        0, 2, nullptr, &colorStream);
    PrintHResult("Open Color Stream", hr);

    if (FAILED(hr)) {
        std::cout << "Failed to open color stream - adapter not providing enough power!" << std::endl;
        pNuiSensor->NuiShutdown();
        pNuiSensor->Release();
        std::cin.get();
        return -1;
    }

    std::cout << "\n*** SUCCESS! Stream opened despite power warning! ***" << std::endl;
    std::cout << "Your adapter works, just doesn't have proper detection circuit." << std::endl;
    std::cout << "\nPress ESC to exit...\n" << std::endl;

    cv::namedWindow("Kinect Color", cv::WINDOW_AUTOSIZE);

    int frameCount = 0;
    while (true) {
        NUI_IMAGE_FRAME imageFrame;
        hr = pNuiSensor->NuiImageStreamGetNextFrame(colorStream, 1000, &imageFrame);

        if (SUCCEEDED(hr)) {
            INuiFrameTexture* pTexture = imageFrame.pFrameTexture;
            NUI_LOCKED_RECT lockedRect;

            hr = pTexture->LockRect(0, &lockedRect, nullptr, 0);
            if (SUCCEEDED(hr) && lockedRect.Pitch != 0) {
                cv::Mat image(480, 640, CV_8UC4, lockedRect.pBits);
                cv::Mat displayImage;
                cv::cvtColor(image, displayImage, cv::COLOR_BGRA2BGR);
                cv::imshow("Kinect Color", displayImage);

                frameCount++;
                if (frameCount == 1) {
                    std::cout << "First frame received! Camera is working!" << std::endl;
                }
            }
            pTexture->UnlockRect(0);
            pNuiSensor->NuiImageStreamReleaseFrame(colorStream, &imageFrame);
        }

        if (cv::waitKey(1) == 27) break;
    }

    cv::destroyAllWindows();
    pNuiSensor->NuiShutdown();
    pNuiSensor->Release();

    std::cout << "\nTotal frames: " << frameCount << std::endl;
    std::cout << "Press enter to exit." << std::endl;
    std::cin.get();

    return 0;
}