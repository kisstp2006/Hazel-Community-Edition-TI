import os
import subprocess
import sys
from pathlib import Path

import Utils
import re

from io import BytesIO
from urllib.request import urlopen
from zipfile import ZipFile

import colorama
from colorama import Fore
from colorama import Back
from colorama import Style

import json
from urllib.request import urlopen

VULKAN_SDK = os.environ.get('VULKAN_SDK')
HAZEL_REQUIRED_VULKAN_VERSION = '1.3' # Any 1.3 or higher version is fine
VULKAN_SDK_LOCAL_PATH = 'Hazel/vendor/VulkanSDK'
VULKAN_SDK_EXE_PATH = f'{VULKAN_SDK_LOCAL_PATH}/VulkanSDK.exe'

colorama.init()

def get_latest_1_3_version():
    url = 'https://vulkan.lunarg.com/sdk/versions/windows.json'
    data = json.load(urlopen(url))
    for version in data:
        if version.startswith('1.3.'):
            return version
    return None

def InstallVulkanSDK():
    Path(VULKAN_SDK_LOCAL_PATH).mkdir(parents=True, exist_ok=True)
    version = get_latest_1_3_version()
    if version:
        download_url = f'https://sdk.lunarg.com/sdk/download/{version}/windows/vulkan_sdk.exe'
        print(f'Downloading Vulkan SDK version {version} from {download_url}')
        Utils.DownloadFile(download_url, VULKAN_SDK_EXE_PATH)
    else:
        print("No Vulkan SDK 1.3 version found!")
        return
    print("Running Vulkan SDK installer...")
    print(f"{Style.BRIGHT}{Back.YELLOW}Make sure to install shader debug libs if you want to build in Debug!")
    print(f"Follow instructions on https://docs.hazelengine.com/GettingStarted#vulkan{Style.RESET_ALL}")
    os.startfile(os.path.abspath(VULKAN_SDK_EXE_PATH))
    print(f"{Style.BRIGHT}{Back.RED}Re-run this script after installation{Style.RESET_ALL}")

def InstallVulkanPrompt():
    print("Would you like to install the Vulkan SDK?")
    install = Utils.YesOrNo()
    if install:
        InstallVulkanSDK()
        quit()

def ExtractVersion(path):
    match = re.search(r'\d+\.\d+', path)
    if match:
        return match.group(0)
    return None

def CheckVulkanSDK():
    if VULKAN_SDK is None:
        print(f"{Style.BRIGHT}{Back.RED}You don't have the Vulkan SDK installed!{Style.RESET_ALL}")
        InstallVulkanPrompt()
        return False
    else:
        print(f"Located Vulkan SDK at {VULKAN_SDK}")
        version = ExtractVersion(VULKAN_SDK)
        if version is None:
            print(f"{Style.BRIGHT}{Back.RED}Could not determine Vulkan SDK version! (Hazel requires at least {HAZEL_REQUIRED_VULKAN_VERSION}){Style.RESET_ALL}")
            InstallVulkanPrompt()
            return False
        elif float(version) < float(HAZEL_REQUIRED_VULKAN_VERSION):
            print(f"{Style.BRIGHT}{Back.RED}You don't have the correct Vulkan SDK version! (Hazel requires at least {HAZEL_REQUIRED_VULKAN_VERSION}){Style.RESET_ALL}")
            InstallVulkanPrompt()
            return False

    print(f"{Style.BRIGHT}{Back.GREEN}Correct Vulkan SDK located at {VULKAN_SDK}{Style.RESET_ALL}")
    return True

def CheckVulkanSDKDebugLibs():
    shadercdLib = Path(f"{VULKAN_SDK}/Lib/shaderc_sharedd.lib")
    if not shadercdLib.exists():
        print(f"{Style.BRIGHT}{Back.YELLOW}Warning: No Vulkan SDK debug libs found. (Checked {shadercdLib})")
        print(f"{Back.RED}Debug builds are not possible.{Style.RESET_ALL}")
        print("Please install Vulkan SDK debug libs as shown in https://docs.hazelengine.com/GettingStarted#vulkan")
        return False

    return True